import * as THREE from 'three';
import { OrbitControls } from 'three/examples/jsm/controls/OrbitControls.js';
import { GLTFLoader } from 'three/examples/jsm/loaders/GLTFLoader.js';
import { RoomEnvironment } from 'three/examples/jsm/environments/RoomEnvironment.js';
import {
  CAMERA_PRESETS,
  EXPLODE_OFFSETS,
  KINEMATICS,
  SUBSYSTEMS,
  TOOLS,
  type SubsystemInfo,
} from './atcData';
import type { ATCSimulation } from './atcSimulation';

export class ATCScene {
  private container: HTMLElement;
  private calloutsLayer: HTMLElement;
  private renderer: THREE.WebGLRenderer;
  private scene: THREE.Scene;
  private camera: THREE.PerspectiveCamera;
  private controls: OrbitControls;

  private rootGroup = new THREE.Group();
  private nodeMap = new Map<string, THREE.Object3D>();
  private basePositions = new Map<string, THREE.Vector3>();
  private meshToSubsystem = new Map<THREE.Object3D, SubsystemInfo>();
  private originalMaterials = new Map<THREE.Mesh, THREE.Material | THREE.Material[]>();
  private headMeshes: THREE.Mesh[] = [];

  // Visual helpers (IR beam, station marker, sensor LEDs)
  private irBeam!: THREE.Mesh;
  private irBeamMat!: THREE.MeshBasicMaterial;
  private irSpotDisc!: THREE.Mesh;
  private irSpotMat!: THREE.MeshBasicMaterial;
  private stationRing!: THREE.Mesh;

  // Callout pins
  private calloutElements = new Map<string, HTMLButtonElement>();
  public showLabels = true;
  public xrayHead = false;
  public explodeAmount = 0; // 0..1

  // Camera tweening
  private camTween: {
    startPos: THREE.Vector3;
    endPos: THREE.Vector3;
    startTarget: THREE.Vector3;
    endTarget: THREE.Vector3;
    t: number;
  } | null = null;

  private raycaster = new THREE.Raycaster();
  private pointerDownPos = new THREE.Vector2();
  private onSelectSubsystem?: (sub: SubsystemInfo | null) => void;

  constructor(
    container: HTMLElement,
    calloutsLayer: HTMLElement,
    onSelectSubsystem?: (sub: SubsystemInfo | null) => void,
  ) {
    this.container = container;
    this.calloutsLayer = calloutsLayer;
    this.onSelectSubsystem = onSelectSubsystem;

    this.scene = new THREE.Scene();
    // Transparent canvas so the steel-blue CSS atmospheric background shows behind 3D model
    const w = Math.max(1, container.clientWidth);
    const h = Math.max(1, container.clientHeight);
    this.camera = new THREE.PerspectiveCamera(38, w / h, 2, 3000);
    const iso = CAMERA_PRESETS.iso;
    this.camera.position.set(...iso.pos);

    this.renderer = new THREE.WebGLRenderer({
      antialias: true,
      alpha: true,
      powerPreference: 'high-performance',
    });
    this.renderer.setClearColor(0x000000, 0);
    this.renderer.setSize(w, h);
    this.renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
    this.renderer.toneMapping = THREE.ACESFilmicToneMapping;
    this.renderer.toneMappingExposure = 1.08;
    this.renderer.shadowMap.enabled = true;
    this.renderer.shadowMap.type = THREE.PCFSoftShadowMap;
    container.appendChild(this.renderer.domElement);

    const pmrem = new THREE.PMREMGenerator(this.renderer);
    this.scene.environment = pmrem.fromScene(new RoomEnvironment(), 0.04).texture;
    this.scene.environmentIntensity = 0.65;
    pmrem.dispose();

    this.controls = new OrbitControls(this.camera, this.renderer.domElement);
    this.controls.enableDamping = true;
    this.controls.dampingFactor = 0.07;
    this.controls.target.set(...iso.target);
    this.controls.minDistance = 75;
    this.controls.maxDistance = 680;
    this.controls.maxPolarAngle = Math.PI * 0.56;

    this.setupLightingAndFloor();
    this.setupVisualGuides();
    this.createCallouts();
    this.bindEvents();
  }

  private setupLightingAndFloor(): void {
    const hemi = new THREE.HemisphereLight('#dceeff', '#182230', 0.65);
    this.scene.add(hemi);

    const key = new THREE.DirectionalLight('#fff8ed', 2.0);
    key.position.set(-180, 320, 220);
    key.castShadow = true;
    key.shadow.mapSize.set(2048, 2048);
    key.shadow.camera.near = 60;
    key.shadow.camera.far = 900;
    const d = 220;
    key.shadow.camera.left = -d;
    key.shadow.camera.right = d;
    key.shadow.camera.top = d;
    key.shadow.camera.bottom = -d;
    key.shadow.bias = -0.0005;
    this.scene.add(key);

    const rim = new THREE.DirectionalLight('#7cc7ff', 0.95);
    rim.position.set(240, 180, -210);
    this.scene.add(rim);

    // Subtle transparent shadow-catcher & faint cyan studio grid at foot bottom (y = -8 mm)
    const floorGeo = new THREE.PlaneGeometry(1400, 1400);
    const floorMat = new THREE.ShadowMaterial({ opacity: 0.28 });
    const floor = new THREE.Mesh(floorGeo, floorMat);
    floor.rotation.x = -Math.PI / 2;
    floor.position.set(60, -8.1, 0);
    floor.receiveShadow = true;
    this.scene.add(floor);

    const grid = new THREE.GridHelper(600, 30, '#36e7ff', '#8ac2e8');
    grid.position.set(60, -8.0, 0);
    const gridMats = Array.isArray(grid.material) ? grid.material : [grid.material];
    gridMats.forEach((m) => {
      m.transparent = true;
      m.opacity = 0.22;
    });
    this.scene.add(grid);

    this.scene.add(this.rootGroup);
  }

  private setupVisualGuides(): void {
    // IR beam from sensor under disc up toward index hole
    const beamH = 26;
    const beamGeo = new THREE.CylinderGeometry(1.5, 4.5, beamH, 20, 1, true);
    this.irBeamMat = new THREE.MeshBasicMaterial({
      color: '#22c55e',
      transparent: true,
      opacity: 0.35,
      side: THREE.DoubleSide,
      depthWrite: false,
    });
    this.irBeam = new THREE.Mesh(beamGeo, this.irBeamMat);
    this.irBeam.position.set(KINEMATICS.irSpot[0], KINEMATICS.irSpot[1] + beamH / 2, KINEMATICS.irSpot[2]);
    this.rootGroup.add(this.irBeam);

    const spotGeo = new THREE.RingGeometry(4.5, 7.2, 28);
    this.irSpotMat = new THREE.MeshBasicMaterial({
      color: '#22c55e',
      transparent: true,
      opacity: 0.75,
      side: THREE.DoubleSide,
    });
    this.irSpotDisc = new THREE.Mesh(spotGeo, this.irSpotMat);
    this.irSpotDisc.rotation.x = -Math.PI / 2;
    this.irSpotDisc.position.set(KINEMATICS.irSpot[0], 43.8, KINEMATICS.irSpot[2]);
    this.rootGroup.add(this.irSpotDisc);

    // Subtle change-station highlight ring on top of disc
    const ringGeo = new THREE.RingGeometry(11.5, 13.8, 36);
    const ringMat = new THREE.MeshBasicMaterial({
      color: '#38bdf8',
      transparent: true,
      opacity: 0.45,
      side: THREE.DoubleSide,
    });
    this.stationRing = new THREE.Mesh(ringGeo, ringMat);
    this.stationRing.rotation.x = -Math.PI / 2;
    this.stationRing.position.set(KINEMATICS.changeStation[0], 43.9, KINEMATICS.changeStation[1]);
    this.rootGroup.add(this.stationRing);
  }

  private createCallouts(): void {
    for (const sub of SUBSYSTEMS) {
      if (!sub.calloutPos || !sub.calloutLabel) continue;
      const btn = document.createElement('button');
      btn.className = 'callout-pin';
      btn.textContent = sub.calloutLabel;
      btn.addEventListener('click', (e) => {
        e.stopPropagation();
        this.highlightSubsystem(sub.id);
        this.onSelectSubsystem?.(sub);
      });
      this.calloutsLayer.appendChild(btn);
      this.calloutElements.set(sub.id, btn);
    }
  }

  public async loadModel(url: string): Promise<void> {
    const loader = new GLTFLoader();
    const gltf = await loader.loadAsync(url);
    const model = gltf.scene;

    model.traverse((obj) => {
      if (obj.name) {
        this.nodeMap.set(obj.name, obj);
        this.basePositions.set(obj.name, obj.position.clone());
      }
      if ((obj as THREE.Mesh).isMesh) {
        const mesh = obj as THREE.Mesh;
        mesh.castShadow = true;
        mesh.receiveShadow = true;
        this.originalMaterials.set(mesh, mesh.material);
      }
    });

    // Map each named node to its SubsystemInfo for click-to-inspect
    for (const sub of SUBSYSTEMS) {
      for (const n of sub.nodes) {
        const node = this.nodeMap.get(n);
        if (!node) continue;
        node.traverse((child) => {
          if ((child as THREE.Mesh).isMesh) {
            this.meshToSubsystem.set(child, sub);
          }
        });
      }
    }

    // Collect Carriage_Head meshes for X-Ray mode
    const headNode = this.nodeMap.get('Carriage_Head');
    if (headNode) {
      headNode.traverse((child) => {
        if ((child as THREE.Mesh).isMesh) {
          this.headMeshes.push(child as THREE.Mesh);
        }
      });
    }

    this.rootGroup.add(model);
  }

  public setXrayHead(enabled: boolean): void {
    this.xrayHead = enabled;
    for (const mesh of this.headMeshes) {
      const orig = this.originalMaterials.get(mesh);
      if (!orig) continue;
      if (enabled) {
        const clone = (Array.isArray(orig) ? orig[0] : orig).clone() as THREE.MeshStandardMaterial;
        clone.transparent = true;
        clone.opacity = 0.25;
        clone.depthWrite = false;
        mesh.material = clone;
      } else {
        mesh.material = orig;
      }
    }
  }

  public highlightSubsystem(subId: string | null): void {
    for (const [id, btn] of this.calloutElements) {
      btn.classList.toggle('active', id === subId);
    }
    const targetSub = subId ? SUBSYSTEMS.find((s) => s.id === subId) ?? null : null;

    for (const [mesh, orig] of this.originalMaterials) {
      const isHead = this.xrayHead && this.headMeshes.includes(mesh);
      if (isHead) continue;

      const owner = this.meshToSubsystem.get(mesh);
      if (!targetSub) {
        mesh.material = orig;
      } else if (owner?.id === targetSub.id) {
        const m = (Array.isArray(orig) ? orig[0] : orig).clone() as THREE.MeshStandardMaterial;
        m.emissive = new THREE.Color('#1d4ed8');
        m.emissiveIntensity = 0.35;
        mesh.material = m;
      } else {
        const m = (Array.isArray(orig) ? orig[0] : orig).clone() as THREE.MeshStandardMaterial;
        m.transparent = true;
        m.opacity = 0.28;
        mesh.material = m;
      }
    }
  }

  public setCameraPreset(key: string): void {
    const preset = CAMERA_PRESETS[key];
    if (!preset) return;
    this.camTween = {
      startPos: this.camera.position.clone(),
      endPos: new THREE.Vector3(...preset.pos),
      startTarget: this.controls.target.clone(),
      endTarget: new THREE.Vector3(...preset.target),
      t: 0,
    };
  }

  public syncFromSim(sim: ATCSimulation, dtSec: number): void {
    // 1. Apply Exploded View offsets to static and sub-nodes
    const ex = this.explodeAmount;
    for (const [name, offset] of Object.entries(EXPLODE_OFFSETS)) {
      const node = this.nodeMap.get(name);
      const base = this.basePositions.get(name);
      if (!node || !base) continue;
      if (name.startsWith('Tool_')) continue; // Tools handled dynamically below
      node.position.set(
        base.x + offset[0] * ex,
        base.y + offset[1] * ex,
        base.z + offset[2] * ex,
      );
    }

    // 2. Magazine Rotor rotation
    const magNode = this.nodeMap.get('Magazine_Rotor');
    if (magNode) {
      magNode.rotation.y = (sim.magAngleDeg * Math.PI) / 180;
    }

    // 3. Crank rotation around +X
    const crankNode = this.nodeMap.get('Crank');
    if (crankNode) {
      crankNode.rotation.x = (sim.crankAngleDeg * Math.PI) / 180;
    }

    // 4. Carriage vertical Y slide
    const carriageNode = this.nodeMap.get('Carriage_Group');
    if (carriageNode) {
      carriageNode.position.y = sim.carriageDeltaY;
    }

    // 5. Keyhole Latch rotation around +Y
    const latchNode = this.nodeMap.get('Latch');
    if (latchNode) {
      latchNode.rotation.y = (sim.latchAngleDeg * Math.PI) / 180;
    }

    // 6. Microswitch ID reader levers S0, S1, S2
    const leverNames = ['Lever_S0', 'Lever_S1', 'Lever_S2'];
    leverNames.forEach((lname, idx) => {
      const ln = this.nodeMap.get(lname);
      if (ln) ln.rotation.y = (sim.leverAnglesDeg[idx] * Math.PI) / 180;
    });

    // 7. Tools T1..T4 dynamic positions (magazine pocket OR held in spindle)
    const poses = sim.getToolPoses();
    for (const pose of poses) {
      const spec = TOOLS[pose.id - 1];
      const tNode = this.nodeMap.get(spec.nodeName);
      if (!tNode) continue;
      tNode.visible = pose.visible;
      if (!pose.visible) continue;
      const off = EXPLODE_OFFSETS[spec.nodeName] ?? [0, 0, 0];
      tNode.position.set(
        pose.x + off[0] * ex,
        pose.y + off[1] * ex,
        pose.z + off[2] * ex,
      );
      tNode.rotation.y = pose.rotY;
    }

    // 8. IR optical beam visualization
    if (sim.irActive) {
      this.irBeamMat.color.set('#22c55e');
      this.irBeamMat.opacity = 0.45;
      this.irSpotMat.color.set('#22c55e');
      this.irSpotMat.opacity = 0.85;
    } else {
      this.irBeamMat.color.set('#ef4444');
      this.irBeamMat.opacity = 0.16;
      this.irSpotMat.color.set('#ef4444');
      this.irSpotMat.opacity = 0.25;
    }
    this.irBeam.visible = ex < 0.2;
    this.irSpotDisc.visible = ex < 0.2;
    this.stationRing.visible = ex < 0.2;

    // 9. Camera preset interpolation
    if (this.camTween) {
      this.camTween.t = Math.min(1, this.camTween.t + dtSec * 2.8);
      const u = 1 - Math.pow(1 - this.camTween.t, 3);
      this.camera.position.lerpVectors(this.camTween.startPos, this.camTween.endPos, u);
      this.controls.target.lerpVectors(this.camTween.startTarget, this.camTween.endTarget, u);
      if (this.camTween.t >= 1) this.camTween = null;
    }

    this.controls.update();
    this.updateCalloutPositions();
    this.renderer.render(this.scene, this.camera);
  }

  private updateCalloutPositions(): void {
    const w = this.container.clientWidth;
    const h = this.container.clientHeight;
    const v = new THREE.Vector3();
    const ex = this.explodeAmount;
    const inspBox = document.getElementById('inspector-card');
    const inspVisible = inspBox && !inspBox.hidden;

    for (const sub of SUBSYSTEMS) {
      const btn = this.calloutElements.get(sub.id);
      if (!btn || !sub.calloutPos) continue;
      if (!this.showLabels) {
        btn.style.display = 'none';
        continue;
      }
      const primaryNode = sub.nodes[0];
      const off = EXPLODE_OFFSETS[primaryNode] ?? [0, 0, 0];
      v.set(
        sub.calloutPos[0] + off[0] * ex,
        sub.calloutPos[1] + off[1] * ex,
        sub.calloutPos[2] + off[2] * ex,
      );
      v.project(this.camera);
      if (v.z > 1 || v.z < -1) {
        btn.style.display = 'none';
        continue;
      }
      const x = (v.x * 0.5 + 0.5) * w;
      const y = (-v.y * 0.5 + 0.5) * h;
      const inInspectorRect = inspVisible && x < 375 && y > h - 290;
      const inNarrationRect = x < 455 && y < 145;
      if (x < 40 || x > w - 40 || y < 50 || y > h - 48 || inInspectorRect || inNarrationRect) {
        btn.style.display = 'none';
        continue;
      }
      btn.style.display = 'inline-flex';
      btn.style.left = `${x.toFixed(1)}px`;
      btn.style.top = `${y.toFixed(1)}px`;
    }
  }

  private bindEvents(): void {
    window.addEventListener('resize', () => this.resize());

    const dom = this.renderer.domElement;
    dom.addEventListener('pointerdown', (e) => {
      this.pointerDownPos.set(e.clientX, e.clientY);
      this.camTween = null;
    });

    dom.addEventListener('pointerup', (e) => {
      const moved = Math.hypot(e.clientX - this.pointerDownPos.x, e.clientY - this.pointerDownPos.y);
      if (moved > 5) return; // Was orbiting/panning

      const rect = dom.getBoundingClientRect();
      const ndc = new THREE.Vector2(
        ((e.clientX - rect.left) / rect.width) * 2 - 1,
        -((e.clientY - rect.top) / rect.height) * 2 + 1,
      );
      this.raycaster.setFromCamera(ndc, this.camera);
      const hits = this.raycaster.intersectObjects(this.rootGroup.children, true);
      for (const hit of hits) {
        const sub = this.meshToSubsystem.get(hit.object);
        if (sub) {
          this.highlightSubsystem(sub.id);
          this.onSelectSubsystem?.(sub);
          return;
        }
      }
      this.highlightSubsystem(null);
      this.onSelectSubsystem?.(null);
    });
  }

  public resize(): void {
    const w = Math.max(1, this.container.clientWidth);
    const h = Math.max(1, this.container.clientHeight);
    this.camera.aspect = w / h;
    this.camera.updateProjectionMatrix();
    this.renderer.setSize(w, h);
  }
}
