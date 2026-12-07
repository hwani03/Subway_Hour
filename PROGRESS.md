# Defense 작업 기록

작업이 중간에 멈춰도 여기서 이어갈 수 있도록 진행 상황을 적어 둡니다. 가장 최근 항목이 맨 아래에 있습니다.

- 프로젝트: `C:\Users\User\Desktop\Defense\Defense.uproject` (UE 5.7, C++ 모듈 `Defense`, git 없음)
- 게임: 1인칭 싱글플레이 웨이브 서바이벌 (좀비)
- 빌드 명령:
  ```powershell
  & "C:\Program Files\Epic Games\UE_5.7\Engine\Build\BatchFiles\Build.bat" DefenseEditor Win64 Development "-Project=$env:USERPROFILE\Desktop\Defense\Defense.uproject" -WaitMutex -NoHotReload
  ```
- 화면 확인(스크린샷 자동 저장 → `Saved/Screenshots/WindowsEditor`):
  ```powershell
  & "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe" "$env:USERPROFILE\Desktop\Defense\Defense.uproject" /Game/Maps/Subway -game -windowed -ResX=1280 -ResY=720 -nosound -DefenseViewShot
  ```
  - `-DefenseViewShot`: 허리 사격 / 조준 / 조준 사격 / 허리 사격 / 재장전 화면을 순서대로 5장 저장
  - `-DefenseShot`: 무적 상태로 가까이 온 좀비를 바라보며 3장 저장
  - `-DefenseProbe`: 바닥 높이와 스폰 포인트 도달 가능 여부를 로그에 남김 (`Saved/Logs/Defense.log`)

---

## 1단계: 프로젝트 생성 (완료)
- C++로 새로 작성: `DefenseCharacter`(1인칭 소총), `DefenseEnemy`, `DefenseGameMode`(웨이브), `DefenseHUD`(캔버스 HUD), `DefensePlayerController`(키 바인딩을 코드로 생성), `DefenseSpawnPoint`, `DefenseSaveGame`
- 테스트 맵 `Maps/Arena`는 `Tools/CreateArena.py`로 생성
- 확인: 빌드 성공. 화면 없이 실행해서 웨이브 → 스폰 → 추적 → 공격 → 사망까지 동작 확인

## 2단계: 지하철 맵 + 좀비 (완료)
- 사용자가 넣은 에셋: `Content/ModularSubwayTunnels`, `Content/ZombieFemale`
- `Maps/Subway`: `Tools/CreateSubway.py`가 `Metro`를 복사한 뒤 PlayerStart, 내비메시 볼륨(지하 구역만), 스폰 포인트 28개를 추가. 기본 맵으로 지정
- `DefenseZombie`: 간호사 좀비. 대기·걷기·공격 시퀀스를 C++에서 직접 재생(AnimBP 없음), 래그돌 사망
- 좀비가 벽에 막히던 문제 수정: 스폰 전에 플레이어까지 경로가 있는지 검사하고, 오래 막히면 직진
- 확인: 좀비가 쫓아와서 공격하고 플레이어가 사망. 스크린샷으로 좀비 모습 확인
- 남은 점: 시작 위치와 이어진 스폰 포인트는 28개 중 2개뿐(맵이 문·계단으로 나뉨). 대부분은 플레이어 주변의 갈 수 있는 지점에서 스폰됨

## 3단계: 총·팔 (진행 중)
- 수업 프로젝트(`Desktop\TPSProject_P5`, UE 5.7)에서 복사, 경로 유지:
  - `Content/Weapons/Rifle` (SKM_Rifle 등)
  - `Content/Characters/Mannequins/{Meshes,Materials,Textures,Rigs,Anims/Rifle}`
  - 깨진 참조 0개 확인
- 팔 구성: `SKM_Manny_Simple` 전신을 카메라에 붙이고 머리·다리 뼈를 숨김
  - UE 5.7 1인칭 렌더링(FOV 70, 스케일 0.6)으로 벽 파고듦 방지
  - 첫 프레임에 머리 뼈 위치를 재서 눈을 카메라에 맞춤
- 총: `HandGrip_R` 소켓에 붙임. 총의 `GripPoint`를 오른손에 두고, 총열(Muzzle 소켓의 X축)을 시선 방향으로 자동 정렬
- 위치는 총구가 화면 어디에 올지로 정함: `HipMuzzleTarget`, `AimMuzzleTarget` (카메라 기준 앞·오른쪽·위)
- 애니메이션:
  - 대기는 `MF_Rifle_Idle_ADS` 사용
  - 걷기·사격·재장전·꺼내기 애니메이션은 3인칭용이라 몸통이 돌아가 총이 화면 밖으로 나감. 그래서 쓰지 않고 코드로 처리: 사격 반동, 재장전 시 총 내리기, 꺼낼 때 올라오기, 걸을 때 흔들림
  - 해당 애니메이션 슬롯(`ArmsWalkAnim` 등)은 남겨둠. 1인칭 애니메이션을 넣으면 그걸 사용
- 확인한 것: 조준(ADS) 화면은 가늠쇠가 중앙에 오고 왼손이 총열 덮개를 잡음. 허리 사격 자세도 정상
- 허리 위치(`HipMuzzleTarget` = 62, 11, -10)와 재장전 시 내리는 폭(-5, -5, -9) 조정 후 스크린샷 확인 완료 (00038~00042): 허리·조준·사격·재장전 모두 총이 화면 안에 보임
  - 허리 자세에서 총 끝이 오른쪽 아래 탄약 숫자와 겹치던 문제: 탄약 표시를 왼쪽 아래(HP 위)로 옮김 (`DefenseHUD.cpp`). 조준 자세에서는 총이 아래 가운데를 차지해서 왼쪽 끝만 모든 자세에서 비어 있음. 스크린샷 00043~00047로 확인 완료
- README에 총·팔 내용 추가 (완료)
- 아직 안 한 것: 직접 마우스로 플레이하며 손맛 확인, 권총·저격총, 1인칭 템플릿 ABP, 사운드·이펙트

## 4단계: PPT용 스크린샷 (사용자 요청으로 중단)
- `-DefensePptShot` 옵션 추가 (`DefenseGameMode.cpp`의 `RunPptShot`): 배경(레벨 카메라, HUD 없음) → 타이틀 → 좀비 등장(먼/가까운) → 정조준·허리 사격·처치 → 웨이브 클리어 순으로 자동 캡처 후 종료. 파일 이름 `Ppt_NN_장면.png`
- 1차 실행 문제: 클리어 단계 조건 실수로 `clear` 사진을 끝없이 찍음(289장). 사용자가 직접 창을 닫고 사진을 지움
- 수정: 클리어 단계 반복 버그 고침 + 총 10장 상한(넘으면 즉시 종료). 구성: 배경 3, 타이틀 1, 좀비 등장 2(먼/가까운), 처치 1, 정조준 사격 1, 허리 사격 1, 클리어 1
- 상태: 수정 후 빌드 성공. 다시 캡처는 아직 안 함 (사용자 확인 대기)
- 이어서 하려면: 에디터를 닫고 빌드한 뒤 아래 명령 실행
  ```powershell
  & "C:\Program Files\Epic Games\UE_5.7\Engine\Binaries\Win64\UnrealEditor.exe" "$env:USERPROFILE\Desktop\Defense\Defense.uproject" /Game/Maps/Subway -game -windowed -ResX=1920 -ResY=1080 -nosound -DefensePptShot
  ```

## 시도했다가 버린 방법 (반복하지 않기)
- 총을 `weapon_r` 뼈에 붙이기: 애니메이션이 이 뼈를 움직이지 않아서 총이 발밑에 생김
- 총구 방향을 오른손→왼손 선이나 GripPoint→Muzzle 선에 맞추기: 총이 위나 옆으로 기울어짐
- 3인칭 사격·재장전 애니메이션을 오른손 고정(핀)으로 보정하기: 몸통 회전 때문에 여전히 화면 밖으로 나감
- 에디터 파이썬(commandlet)에서 라인 트레이스: 충돌이 동작하지 않음. 바닥 측정은 게임 실행 중에 해야 함
