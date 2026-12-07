# Subway Hour (Defense)

언리얼 엔진 5.7 기반 **1인칭 싱글플레이 웨이브 서바이벌** 게임입니다.
지하철 터널에서 몰려오는 좀비를 소총으로 막아내며 최대한 오래 버티는 것이 목표입니다.
언리얼 프로젝트 이름은 `Defense`(`Defense.uproject`)이며, 멀티플레이·EOS·세션 코드가 없는 독립 프로젝트입니다.

- 엔진: Unreal Engine 5.7 (C++ 프로젝트, Visual Studio 필요)
- 맵: `Content/Maps/Subway` (지하철 터널)
- 저장소에 포함하지 않은 것: 빌드·캐시 폴더(`Binaries`, `Intermediate`, `Saved`, `DerivedDataCache`), 게임에서 쓰지 않는 에셋 팩 원본 샘플(`ModularSubwayTunnels/Scenes`, `ZombieFemale/Demo`, `ZombieFemale/Asset/Level`). 자세한 목록은 `.gitignore`를 보세요.

## 열기

1. `Defense.uproject`를 더블클릭합니다. 모듈을 다시 빌드하라는 창이 뜨면 **예**를 누릅니다.
   - 직접 빌드하려면 아래 명령을 실행합니다.
     ```powershell
     & "C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\Build.bat" DefenseEditor Win64 Development "-Project=$env:USERPROFILE\Desktop\Defense\Defense.uproject" -WaitMutex
     ```
2. 에디터에서 **Play**를 누르면 기본 맵 `Maps/Subway`(지하철 터널)에서 바로 시작합니다. 테스트용 `Maps/Arena`도 남아 있습니다.

## 들어간 에셋

| 에셋 | 위치 | 쓰는 곳 |
|---|---|---|
| 지하철 터널 팩 | `Content/ModularSubwayTunnels` | 원본 `Scenes/Metro`를 복사해 `Maps/Subway`로 만듦 (원본은 그대로) |
| 좀비 (간호사) | `Content/ZombieFemale` | `DefenseZombie` 클래스 — 메시, 대기·걷기·공격 애니메이션, 래그돌 |
| 소총 | `Content/Weapons/Rifle` (수업 프로젝트 TPSProject_P5에서 복사) | `SKM_Rifle` — 플레이어 총 |
| 마네킹 팔 | `Content/Characters/Mannequins/{Meshes,Materials,Textures,Rigs,Anims/Rifle}` (같은 곳에서 복사) | `SKM_Manny_Simple` — 1인칭 팔, `MF_Rifle_Idle_ADS` — 대기 자세 |

- 좀비는 애니메이션 블루프린트 없이 C++이 시퀀스를 직접 재생합니다. 걷기 속도에 맞춰 재생 속도가 바뀌고, 공격은 모션 중간(약 42%) 시점에 피해가 들어갑니다. 뒤로 물러나면 피할 수 있습니다.
- 좀비 에셋 경로는 `Source/Defense/DefenseZombie.cpp`에 적혀 있습니다. `ZombieFemale` 폴더를 옮기면 이 경로도 고쳐야 하며, 못 찾으면 기본 도형 적으로 대체됩니다.
- 사운드와 이펙트 칸은 비어 있습니다. 비어 있어도 게임은 동작합니다.

### 총·팔 메모
- 마네킹 전신을 카메라에 붙이고 머리·다리 뼈(`neck_01`, `thigh_l`, `thigh_r`)를 숨겨 팔만 보이게 합니다. 시작 후 2번째 프레임에 머리 위치를 재서 눈을 카메라에 맞춥니다.
- 총은 `HandGrip_R` 소켓에 붙고, 총의 `GripPoint`가 오른손에 오도록, 총구(Muzzle 소켓)가 시선 방향을 향하도록 자동 정렬됩니다.
- UE 5.7 1인칭 렌더링(FOV 70, 스케일 0.6)을 써서 벽에 가까이 가도 총이 벽을 뚫고 들어가지 않습니다.
- 위치 조정은 `DefenseCharacter`의 값으로 합니다 (`DefenseCharacter.h` 기본값, 또는 이 클래스로 만든 블루프린트의 디테일 패널) (모두 카메라 기준 앞·오른쪽·위, cm):
  - `HipMuzzleTarget` (62, 11, -10): 허리 사격 때 총구 위치
  - `AimMuzzleTarget` (62, 0, -6): 조준 때 총구 위치 (Y=0이면 화면 중앙)
  - `FirstPersonFieldOfView`, `FirstPersonScale`: 팔·총이 그려지는 시야각과 크기
- 수업 프로젝트의 사격·재장전·꺼내기·걷기 애니메이션은 3인칭용이라 몸통이 돌아가 총이 화면 밖으로 나갑니다. 그래서 쓰지 않고, 반동·재장전 때 총 내리기·꺼낼 때 올라오기·걸을 때 흔들림을 코드로 처리합니다.
  - `ArmsWalkAnim`, `ArmsFireAnim`, `ArmsReloadAnim`, `ArmsEquipAnim`, `ArmsDryFireAnim` 칸은 남아 있으니 1인칭용 애니메이션을 넣으면 그것을 재생합니다.
- 화면 확인: `-DefenseViewShot` 옵션으로 실행하면 허리 / 조준 / 조준 사격 / 허리 사격 / 재장전 스크린샷 5장이 `Saved/Screenshots/WindowsEditor`에 저장됩니다.

### Subway 맵 메모
- `Tools/CreateSubway.py`가 Metro를 복사한 뒤 PlayerStart, 지하 구역만 덮는 NavMeshBoundsVolume, 좀비 스폰 포인트 28개를 추가합니다.
- 맵이 넓어서(약 140 m × 290 m) 좀비는 플레이어 주변에서, 플레이어에게 보이지 않는 곳을 우선으로 스폰됩니다.
- 스폰 전에 플레이어까지 걸어갈 수 있는 경로가 있는지 확인합니다. 현재 시작 위치에서 경로가 이어지는 스폰 포인트는 28개 중 2개뿐이라(문·계단으로 구역이 나뉨), 나머지는 플레이어 주변의 갈 수 있는 지점에서 나옵니다.
  - 에디터에서 `P` 키로 내비메시(초록색)를 보면서 스폰 포인트나 PlayerStart를 옮기면 됩니다.

## 조작

| 키 | 동작 |
|---|---|
| WASD / 마우스 | 이동 / 시점 |
| 좌클릭 | 연사 |
| 우클릭 | 정조준 (0.5초, FOV 90 → 65, 감도 감소) |
| R | 재장전 |
| Shift | 달리기 (전진 중) |
| C / 왼쪽 Ctrl | 앉기 토글 |
| Space | 점프 |
| P / Esc | 일시정지 |
| Enter | 재시작 (사망·일시정지 중) |
| F10 | 종료 (사망·일시정지 중) |

## 게임 규칙

- 첫 웨이브는 5초 뒤 시작하고, 웨이브 사이 휴식은 8초입니다.
- 웨이브 N의 적 수는 `4 + 3×(N-1)`입니다. 웨이브가 오를수록 적의 체력·속도·공격력이 올라갑니다.
- 새 웨이브가 시작되면 체력 35를 회복하고 예비 탄약 60발을 받습니다.
- 헤드샷 피해는 2배이며, 헤드샷 킬 점수도 2배입니다. 웨이브를 클리어하면 보너스 점수를 받습니다.
- 최고 기록(생존한 웨이브 수)은 이 PC의 `Saved/SaveGames`에 저장됩니다.

## 코드 구조 (`Source/Defense`)

| 파일 | 역할 |
|---|---|
| `DefenseCharacter` | 1인칭 캐릭터: 이동, 정조준, 히트스캔 사격, 반동·탄퍼짐, 재장전, 체력 |
| `DefenseEnemy` | 근접 적: 내비메시 추적(없거나 막히면 직선 추적), 공격, 헤드샷 판정, 사망, 애니메이션 직접 재생 |
| `DefenseZombie` | `DefenseEnemy` + 좀비 에셋·수치 (게임 모드의 기본 적) |
| `DefenseGameMode` | 웨이브 진행, 스폰, 점수, 게임오버/재시작 |
| `DefensePlayerController` | 키 바인딩을 코드로 생성 (Enhanced Input, 에셋 불필요) |
| `DefenseHUD` | 캔버스 HUD: 조준선, 히트마커, 체력, 탄약, 웨이브, 점수 |
| `DefenseSpawnPoint` | 레벨에 배치하는 적 스폰 위치 |
| `DefenseSaveGame` | 최고 기록 저장 |

## 내 에셋 넣기

모든 에셋 슬롯은 비어 있어도 게임이 동작합니다(기본 도형 사용). 에셋을 넣는 순서는 다음과 같습니다.

1. **블루프린트 자식 클래스 만들기**: 콘텐츠 브라우저에서 우클릭 → Blueprint Class → All Classes에서 아래 클래스를 부모로 선택합니다.
   - `DefenseCharacter` → `BP_Player`
   - `DefenseEnemy` → `BP_Enemy`
   - `DefenseGameMode` → `BP_DefenseGameMode`
2. **BP_Player** 디테일 패널:
   - `WeaponMesh`에 총 스태틱 메시를 넣습니다. 총구에 `Muzzle` 소켓이 있으면 그 위치에 총구 화염이 나옵니다.
   - `ArmsMesh`에는 1인칭 팔 스켈레탈 메시를 넣습니다(선택).
   - `Defense|Assets` 항목에 사격·재장전·피격·히트 확인 사운드, 총구 화염·탄착 나이아가라, 탄흔 데칼을 넣습니다.
   - `Defense|Rifle`, `Defense|Aim` 항목에서 데미지, 연사 속도, 반동, FOV를 조절합니다.
3. **BP_Enemy**:
   - `Mesh`에 스켈레탈 메시와 애님 블루프린트를 넣으면 기본 도형이 자동으로 숨겨집니다.
   - 공격·사망 몽타주와 사운드를 넣습니다. 사망 몽타주가 없고 피직스 에셋이 있으면 래그돌로 처리됩니다.
4. **BP_DefenseGameMode**:
   - `Enemy Class`를 `BP_Enemy`로, `Default Pawn Class`를 `BP_Player`로 지정합니다.
   - 웨이브 시작·클리어·게임오버 사운드와 배경음악을 넣습니다.
   - Project Settings → Maps & Modes → Default GameMode를 `BP_DefenseGameMode`로 바꿉니다.

## 맵 바꾸기

`Maps/Arena`는 `Tools/CreateArena.py`가 자동 생성한 테스트 맵입니다. 내 맵으로 바꾸는 순서는 다음과 같습니다.

1. 맵에 `PlayerStart`, `NavMeshBoundsVolume`(적이 걸어다닐 범위 전체), `DefenseSpawnPoint` 여러 개를 배치합니다.
   - 스폰 포인트가 없으면 플레이어 주변 내비메시의 무작위 지점에서 적이 나옵니다.
2. Project Settings → Maps & Modes에서 Game Default Map과 Editor Startup Map을 내 맵으로 바꿉니다.
3. 패키징할 때는 Project Settings → Packaging → Maps to Cook에도 추가합니다.

개발용 실행 옵션:
- `-DefenseProbe`: 20초 뒤 로그에 카메라 아래 바닥 높이와 스폰 포인트별 도달 가능 여부를 남깁니다.
- `-DefenseShot`: 플레이어가 무적이 되고, 가까이 온 좀비를 바라보며 스크린샷 3장을 `Saved/Screenshots`에 저장합니다.

`Tools/CreateSubway.py`로 Subway 맵을 다시 만들 수 있습니다(직접 수정한 내용은 사라집니다). 테스트 맵을 다시 만들려면 아래 명령을 실행합니다(기존 `Arena` 맵을 덮어씁니다).

```powershell
& "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$env:USERPROFILE\Desktop\Defense\Defense.uproject" -run=pythonscript "-script=$env:USERPROFILE\Desktop\Defense\Tools\CreateArena.py" -unattended
```
