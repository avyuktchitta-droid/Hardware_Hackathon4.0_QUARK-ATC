/** @file machine_port.c
 * @brief ESP-IDF task, timer, GPIO and UART adapter for HH4.
 * Controller exclusively owns actuators; input task requests cancellation only.
 * SDK driver allocations occur once at boot and live until reset; application queues/stacks are static.
 */
#include "machine_port.h"
#include "control_link.h"
#include "control_owner.h"
#include "controller_runtime.h"
#include "wireless_runtime.h"
#include "machine.h"
#include "hh4_wiring.h"
#include "app_config.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdatomic.h>
#include "driver/gpio.h"
#include "driver/uart.h"
#include "driver/ledc.h"
#include "driver/gptimer.h"
#include "esp_timer.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"

typedef struct { char text[APP_LINE_BYTES]; } command_t;
typedef struct { char text[APP_TX_BYTES]; } message_t;
static const int output_pins[] = BOARD_HH4_OUTPUT_PINS;
static const int input_pins[] = BOARD_HH4_INPUT_PINS;
static QueueHandle_t commands, messages, snapshots;
static StaticQueue_t command_control, message_control, snapshot_control;
static uint8_t command_storage[APP_COMMAND_DEPTH*sizeof(command_t)];
static uint8_t message_storage[APP_TX_DEPTH*sizeof(message_t)];
static uint8_t snapshot_storage[sizeof(machine_snapshot_t)];
static StaticTask_t task_controls[4];
static StackType_t task_stacks[4][APP_TASK_STACK_BYTES/sizeof(StackType_t)];
static TaskHandle_t tasks[4];
static StaticSemaphore_t timer_control;
static SemaphoreHandle_t timer_done;
static gptimer_handle_t timer;
static atomic_int cancel_code;
static control_owner_state_t ownership;
static portMUX_TYPE ownership_lock = portMUX_INITIALIZER_UNLOCKED;
static atomic_bool armed, controller_busy;
static atomic_uint dropped_tx, rejected_commands, timer_errors;
static atomic_uint input_sample_us;
static bool pwm_configured, started;
static atomic_bool pulse_pending;
static const char *const tag_name = "hh4";

/* Fatal platform init errors return without ever requesting motion. */
static bool checked(esp_err_t result, const char *operation)
{
    if (result == ESP_OK) { return true; }
    ESP_LOGE(tag_name,"%s: %s",operation,esp_err_to_name(result)); return false;
}
uint64_t machine_port_now_us(void) { return (uint64_t)esp_timer_get_time(); }
int machine_port_read(machine_signal_t signal)
{
    if (signal < MACHINE_ID_MSB || signal > MACHINE_IR) { return 0; }
    return gpio_get_level((gpio_num_t)input_pins[signal-MACHINE_ID_MSB]);
}
bool machine_port_write(machine_signal_t signal, int level)
{
    if (signal < MACHINE_MAG1 || signal > MACHINE_DIR || (level != 0 && level != 1)) { return false; }
    if (level != 0 && atomic_load(&cancel_code) != 0) { return false; }
    return gpio_set_level((gpio_num_t)output_pins[signal],(uint32_t)level)==ESP_OK;
}
bool machine_port_enable(bool enabled)
{
    if (enabled && atomic_load(&cancel_code)!=0) { return false; }
    gpio_config_t config={.pin_bit_mask=1ULL<<APP_ENABLE_GPIO,
        .mode=enabled ? GPIO_MODE_OUTPUT_OD : GPIO_MODE_INPUT,
        .pull_up_en=GPIO_PULLUP_ENABLE,.pull_down_en=GPIO_PULLDOWN_DISABLE,.intr_type=GPIO_INTR_DISABLE};
    if (enabled && gpio_set_level(APP_ENABLE_GPIO,BOARD_HH4_ENABLE_ACTIVE_LEVEL)!=ESP_OK) { return false; }
    return gpio_config(&config)==ESP_OK;
}
bool machine_port_latch(uint16_t pulse_us)
{
    if (pulse_us!=0U && (pulse_us<900U || pulse_us>2100U)) { return false; }
    if (pulse_us==0U) {
        if (pwm_configured && ledc_stop(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0,0)!=ESP_OK) { return false; }
        return true;
    }
    if (atomic_load(&cancel_code)!=0) { return false; }
    if (!pwm_configured) {
        ledc_timer_config_t t={.speed_mode=LEDC_LOW_SPEED_MODE,.duty_resolution=LEDC_TIMER_14_BIT,
            .timer_num=LEDC_TIMER_0,.freq_hz=APP_LATCH_FREQUENCY_HZ,.clk_cfg=LEDC_AUTO_CLK};
        if (ledc_timer_config(&t)!=ESP_OK) { return false; }
        ledc_channel_config_t channel={.gpio_num=APP_LATCH_GPIO,.speed_mode=LEDC_LOW_SPEED_MODE,
            .channel=LEDC_CHANNEL_0,.intr_type=LEDC_INTR_DISABLE,.timer_sel=LEDC_TIMER_0,.duty=0,.hpoint=0};
        if (ledc_channel_config(&channel)!=ESP_OK) { return false; }
        pwm_configured=true;
    }
    uint32_t duty=((uint32_t)pulse_us*APP_LATCH_DUTY_SCALE+APP_LATCH_PERIOD_US/2U)/APP_LATCH_PERIOD_US;
    return ledc_set_duty_and_update(LEDC_LOW_SPEED_MODE,LEDC_CHANNEL_0,duty,0)==ESP_OK;
}
/* One shot only: callback always lowers a pending STEP before waking the owner. */
static bool timer_alarm(gptimer_handle_t handle, const gptimer_alarm_event_data_t *event, void *context)
{
    (void)handle; (void)event; (void)context;
    if (pulse_pending) {
        if (gpio_set_level(APP_STEP_GPIO,0)!=ESP_OK) { atomic_store(&cancel_code,4); }
    }
    BaseType_t wake=pdFALSE;
    if (xSemaphoreGiveFromISR(timer_done,&wake)!=pdTRUE) { atomic_store(&cancel_code,4); }
    return wake==pdTRUE;
}
bool machine_port_wait(uint32_t interval_us, bool step_pulse)
{
    if (interval_us==0U || interval_us>APP_TIMER_RESOLUTION_HZ || atomic_load(&cancel_code)!=0) { return false; }
    ESP_ERROR_CHECK(esp_task_wdt_reset());
    pulse_pending=step_pulse;
    if (gptimer_set_raw_count(timer,0)!=ESP_OK) { return false; }
    gptimer_alarm_config_t alarm={.alarm_count=interval_us};
    if (gptimer_set_alarm_action(timer,&alarm)!=ESP_OK) { return false; }
    if (step_pulse && !machine_port_write(MACHINE_STEP,1)) { return false; }
    if (gptimer_start(timer)!=ESP_OK) {
        if (gpio_set_level(APP_STEP_GPIO,0)!=ESP_OK) { atomic_store(&cancel_code,4); }
        return false;
    }
    BaseType_t completed=xSemaphoreTake(timer_done,pdMS_TO_TICKS(APP_TIMER_TIMEOUT_MS)+1U);
    bool stopped=gptimer_stop(timer)==ESP_OK;
    if (step_pulse && gpio_set_level(APP_STEP_GPIO,0)!=ESP_OK) { stopped=false; }
    if (completed!=pdTRUE || !stopped) { atomic_fetch_add(&timer_errors,1U); return false; }
    return atomic_load(&cancel_code)==0;
}
const char *machine_port_cancel_reason(void)
{
    if (atomic_load(&armed) && (uint32_t)((uint32_t)machine_port_now_us()-atomic_load(&input_sample_us))>APP_INPUT_STALE_US) {
        atomic_store(&cancel_code,3);
    }
    switch (atomic_load(&cancel_code)) {
        case 0: return NULL;
        case 1: return "SERIAL_STOP";
        case 2: return "Z_ENDPOINT_OVERLAP";
        case 3: return "INPUT_MONITOR_STALE";
        case 5: return "SERIAL_TAKEOVER";
        default: return "PLATFORM_TIMER_FAILURE";
    }
}
void machine_port_cancel_consumed(void)
{
    if (xQueueReset(commands)!=pdPASS) { atomic_fetch_add(&rejected_commands,1U); }
    atomic_store(&cancel_code,0);
    portENTER_CRITICAL(&ownership_lock);
    control_owner_fault_entered(&ownership);
    portEXIT_CRITICAL(&ownership_lock);
}
void machine_port_print(const char *format,...)
{
    if (format==NULL) { return; }
    message_t message; va_list arguments;
    va_start(arguments,format);
    int length=vsnprintf(message.text,sizeof(message.text),format,arguments);
    va_end(arguments);
    if (length<0 || (size_t)length>=sizeof(message.text)) { atomic_fetch_add(&dropped_tx,1U); return; }
    if (xQueueSend(messages,&message,0)!=pdTRUE) { atomic_fetch_add(&dropped_tx,1U); }
}
void machine_port_publish(const machine_snapshot_t *snapshot)
{
    if (snapshot==NULL) { return; }
    atomic_store(&armed,snapshot->mode!=0);
    atomic_store(&controller_busy,snapshot->busy);
    if (xQueueOverwrite(snapshots,snapshot)!=pdPASS) { atomic_fetch_add(&dropped_tx,1U); }
}
/* The monitor never owns actuators; it only raises a sticky cancellation request. */
static void input_task(void *argument)
{
    (void)argument;
    ESP_ERROR_CHECK(esp_task_wdt_add(NULL));
    uint64_t overlap_start=0; bool overlap=false;
    for (;;) {
        uint64_t now=machine_port_now_us();
        bool both=atomic_load(&armed) && machine_port_read(MACHINE_TOP)==0 && machine_port_read(MACHINE_BOTTOM)==0;
        if (both && !overlap) { overlap_start=now; }
        overlap=both;
        if (both && now-overlap_start>=APP_OVERLAP_US) {
            int expected=0; (void)atomic_compare_exchange_strong(&cancel_code,&expected,2);
        }
        atomic_store(&input_sample_us,(uint32_t)now);
        ESP_ERROR_CHECK(esp_task_wdt_reset());
        vTaskDelay(pdMS_TO_TICKS(APP_MONITOR_PERIOD_MS)+1U);
    }
}
/* Execute serial commands only here; queued commands never recursively dispatch. */
static void controller_task(void *argument)
{
    (void)argument; ESP_ERROR_CHECK(esp_task_wdt_add(NULL)); machine_init();
    command_t command;
    for (;;) {
        machine_poll();
        /* A sub-tick idle period must still block so the idle task can run. */
        const TickType_t idle_ticks = pdMS_TO_TICKS(APP_IDLE_PERIOD_MS);
        const TickType_t receive_ticks = (idle_ticks > 0U) ? idle_ticks : 1U;
        if (xQueueReceive(commands,&command,receive_ticks)==pdTRUE) {
            atomic_store(&controller_busy,true);
            machine_execute(command.text);
            atomic_store(&controller_busy,false);
        }
        machine_poll(); ESP_ERROR_CHECK(esp_task_wdt_reset());
    }
}
/* STOP is recognized after whitespace normalization and never depends on queue space. */
static bool receive_line(command_t *command)
{
    char normalized[APP_LINE_BYTES]; size_t count=0;
    for (size_t i=0;command->text[i]!='\0';++i) {
        unsigned char c=(unsigned char)command->text[i];
        if (isspace(c)==0) { normalized[count++]=(char)toupper(c); }
        else if (count!=0U && normalized[count-1U]!=' ') { normalized[count++]=' '; }
    }
    if (count!=0U && normalized[count-1U]==' ') { --count; }
    normalized[count]='\0';
    if (strcmp(normalized,"STOP")==0) { atomic_store(&cancel_code,1); return true; }
    if (count==0U) { return false; }
    if (strcmp(normalized,"WIFI INFO")==0) {
        char ssid[33], password[33];
        if (wireless_runtime_credentials(ssid,password)) {
            machine_port_print("LOCAL WIFI ACCESS SSID=%s PASSWORD=%s; web control not ready\n",ssid,password);
            memset(password,0,sizeof(password));
        } else { machine_port_print("WIFI credentials unavailable; serial control remains available\n"); }
        return true;
    }
    bool is_acquire = strcmp(normalized,"CONTROL SERIAL")==0;
    bool is_takeover = strcmp(normalized,"CONTROL TAKEOVER")==0;
    bool diagnostic = strcmp(normalized,"STATUS")==0 || strcmp(normalized,"READ")==0 ||
        strcmp(normalized,"CONFIG")==0 || strcmp(normalized,"LIST")==0 ||
        strcmp(normalized,"HELP")==0 || strcmp(normalized,"PINS")==0;
    portENTER_CRITICAL(&ownership_lock);
    bool acquired = false;
    bool takeover = false;
    if (is_acquire) {
        acquired = control_owner_acquire(&ownership,CONTROL_OWNER_SERIAL,
            atomic_load(&controller_busy) || uxQueueMessagesWaiting(commands)!=0U);
    }
    if (is_takeover) { takeover = control_owner_take_serial(&ownership); }
    bool authorized = ownership.owner==CONTROL_OWNER_SERIAL && !ownership.takeover_pending;
    if (takeover) { atomic_store(&cancel_code,5); }
    portEXIT_CRITICAL(&ownership_lock);
    if (is_acquire || is_takeover) {
        machine_port_print("CONTROL serial=%d takeover_stop=%d\n",acquired,takeover);
        return acquired || takeover;
    }
    if (!diagnostic && !authorized) {
        machine_port_print("CONTROL_REQUIRED: send CONTROL SERIAL; CONTROL TAKEOVER stops Wi-Fi control\n");
        return false;
    }
    if (atomic_load(&controller_busy) || atomic_load(&cancel_code)!=0) {
        atomic_fetch_add(&rejected_commands,1U); return false;
    }
    if (xQueueSend(commands,command,0)!=pdTRUE) { atomic_fetch_add(&rejected_commands,1U); return false; }
    return true;
}

bool control_link_submit(const char *text, size_t length)
{
    if (text==NULL || commands==NULL || length==0U || length>=APP_LINE_BYTES) { return false; }
    for (size_t i=0;i<length;++i) {
        if (text[i]=='\0' || text[i]=='\r' || text[i]=='\n') { return false; }
    }
    command_t command={0};
    memcpy(command.text,text,length);
    return receive_line(&command);
}
/* Bounded RX batches yield between iterations so a flooding host cannot starve inputs. */
static void console_task(void *argument)
{
    (void)argument; ESP_ERROR_CHECK(esp_task_wdt_add(NULL));
    command_t line={0}; size_t used=0; bool overflow=false; uint8_t bytes[64];
    for (;;) {
        int received=uart_read_bytes(UART_NUM_0,bytes,sizeof(bytes),pdMS_TO_TICKS(APP_IDLE_PERIOD_MS));
        if (received<0) { atomic_fetch_add(&rejected_commands,1U); }
        for (int i=0;i<received;++i) {
            char c=(char)bytes[i];
            if (c=='\r' || c=='\n') {
                if (!overflow) { line.text[used]='\0'; receive_line(&line); }
                else { atomic_fetch_add(&rejected_commands,1U); }
                used=0; overflow=false;
            } else if (!overflow) {
                if (used+1U<sizeof(line.text) && c!='\0') { line.text[used++]=c; }
                else { overflow=true; }
            }
        }
        ESP_ERROR_CHECK(esp_task_wdt_reset()); vTaskDelay(1);
    }
}
/* Only this task writes application UART output; hardware TX buffering is bounded. */
static void transmit(const char *text)
{
    size_t length=strlen(text);
    int sent=uart_write_bytes(UART_NUM_0,text,length);
    if (sent<0 || (size_t)sent!=length) { atomic_fetch_add(&dropped_tx,1U); }
}
/* JSON profiling reports commanded state, not inferred physical motion success. */
static void telemetry_task(void *argument)
{
    (void)argument; ESP_ERROR_CHECK(esp_task_wdt_add(NULL));
    uint64_t last=0; message_t message; machine_snapshot_t snapshot={0}; char record[1024];
    for (;;) {
        if (xQueueReceive(messages,&message,pdMS_TO_TICKS(APP_IDLE_PERIOD_MS))==pdTRUE) { transmit(message.text); }
        uint64_t now=machine_port_now_us();
        if (now-last >= (uint64_t)APP_TELEMETRY_PERIOD_MS*1000U) {
            last=now;
            if (xQueuePeek(snapshots,&snapshot,0)==pdTRUE) {
                int length=snprintf(record,sizeof(record),
                    "{\"schema\":\"hh4.v1\",\"uptime_us\":%llu,\"mode\":%d,\"busy\":%d,\"fault\":%d,\"reason\":\"%s\",\"map_valid\":%d,\"pocket\":%d,\"held\":%d,\"held_known\":%d,\"z_hold_commanded\":%d,\"latch_command_us\":%u,\"mag_half_steps\":%lld,\"z_command_pulses\":%lu,\"inputs\":%u,\"heap_free_bytes\":%lu,\"heap_min_bytes\":%lu,\"stack_free_bytes\":[%u,%u,%u,%u],\"queue_depth\":%u,\"tx_dropped\":%u,\"command_rejected\":%u,\"timer_errors\":%u}\n",
                    (unsigned long long)snapshot.uptime_us,snapshot.mode,snapshot.busy,snapshot.faulted,snapshot.fault_reason,
                    snapshot.map_valid,snapshot.pocket+1,snapshot.held,snapshot.held_known,snapshot.z_hold_commanded,
                    snapshot.latch_command_us,(long long)snapshot.magazine_half_steps,(unsigned long)snapshot.z_pulses,
                    snapshot.inputs,(unsigned long)esp_get_free_heap_size(),(unsigned long)esp_get_minimum_free_heap_size(),
                    (unsigned)uxTaskGetStackHighWaterMark(tasks[0]),(unsigned)uxTaskGetStackHighWaterMark(tasks[1]),
                    (unsigned)uxTaskGetStackHighWaterMark(tasks[2]),(unsigned)uxTaskGetStackHighWaterMark(tasks[3]),
                    (unsigned)uxQueueMessagesWaiting(commands),atomic_load(&dropped_tx),atomic_load(&rejected_commands),atomic_load(&timer_errors));
                if (length>0 && (size_t)length<sizeof(record)) { transmit(record); }
                else { atomic_fetch_add(&dropped_tx,1U); }
            }
        }
        ESP_ERROR_CHECK(esp_task_wdt_reset()); vTaskDelay(1);
    }
}
bool controller_runtime_start(void)
{
    return machine_port_start();
}

bool machine_port_start(void)
{
    if (started) { return true; }
    if (!machine_port_enable(false)) { return false; }
    for (unsigned i=0;i<sizeof(output_pins)/sizeof(output_pins[0]);++i) {
        if (!checked(gpio_set_level((gpio_num_t)output_pins[i],0),"preload output") ||
            !checked(gpio_set_direction((gpio_num_t)output_pins[i],GPIO_MODE_OUTPUT),"output direction")) { return false; }
    }
    if (!checked(gpio_set_level(APP_LATCH_GPIO,0),"latch preload") ||
        !checked(gpio_set_direction(APP_LATCH_GPIO,GPIO_MODE_OUTPUT),"latch direction")) { return false; }
    for (unsigned i=0;i<sizeof(input_pins)/sizeof(input_pins[0]);++i) {
        gpio_config_t config={.pin_bit_mask=1ULL<<input_pins[i],.mode=GPIO_MODE_INPUT,
            .pull_up_en=i<5U ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE,
            .pull_down_en=GPIO_PULLDOWN_DISABLE,.intr_type=GPIO_INTR_DISABLE};
        if (!checked(gpio_config(&config),"input configuration")) { return false; }
    }
    /* Preserve UART0 console baud and pins selected by ESP-IDF startup.
     * Install its sole application RX consumer without reconfiguring the live console.
     */
    if (!checked(uart_driver_install(UART_NUM_0,APP_UART_BUFFER_BYTES,0,0,NULL,0),"UART install")) { return false; }
    commands=xQueueCreateStatic(APP_COMMAND_DEPTH,sizeof(command_t),command_storage,&command_control);
    messages=xQueueCreateStatic(APP_TX_DEPTH,sizeof(message_t),message_storage,&message_control);
    snapshots=xQueueCreateStatic(1,sizeof(machine_snapshot_t),snapshot_storage,&snapshot_control);
    timer_done=xSemaphoreCreateBinaryStatic(&timer_control);
    if (commands==NULL || messages==NULL || snapshots==NULL || timer_done==NULL) { return false; }
    gptimer_config_t timer_config={.clk_src=GPTIMER_CLK_SRC_DEFAULT,.direction=GPTIMER_COUNT_UP,.resolution_hz=APP_TIMER_RESOLUTION_HZ};
    gptimer_event_callbacks_t callbacks={.on_alarm=timer_alarm};
    if (!checked(gptimer_new_timer(&timer_config,&timer),"timer allocation") ||
        !checked(gptimer_register_event_callbacks(timer,&callbacks,NULL),"timer callback") ||
        !checked(gptimer_enable(timer),"timer enable")) { return false; }
    atomic_store(&input_sample_us,(uint32_t)machine_port_now_us());
    TaskFunction_t functions[]={input_task,controller_task,console_task,telemetry_task};
    const char *names[]={"hh4_inputs","hh4_controller","hh4_console","hh4_telemetry"};
    const UBaseType_t priorities[]={6,5,4,2};
    /* Scheduler suspension keeps tasks from observing partially initialized handles. */
    vTaskSuspendAll();
    for (unsigned i=0;i<4U;++i) {
        tasks[i]=xTaskCreateStatic(functions[i],names[i],APP_TASK_STACK_BYTES,NULL,priorities[i],task_stacks[i],&task_controls[i]);
        configASSERT(tasks[i]!=NULL);
    }
    started=true; (void)xTaskResumeAll(); return true;
}
