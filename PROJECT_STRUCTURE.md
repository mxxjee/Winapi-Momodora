# Momodora WinAPI 프로젝트 구조 및 아키텍처 요약

> 이 문서는 저장소의 실제 C++ 소스를 기준으로 게임 런타임과 맵 에디터의 구조를 정리한다. 빌드 산출물(`Debug/`, `x64/`, `.vs/`)은 아키텍처 분석 대상에서 제외했다.

## 1. 프로젝트 한눈에 보기

이 저장소는 **Win32 API 위에 직접 만든 2D 액션 게임 런타임**과 **스테이지 충돌·상호작용 데이터를 제작하는 전용 에디터**로 구성된다.

핵심 설계는 다음 다섯 가지로 요약된다.

1. `wWinMain`의 비차단 메시지 루프가 `CMainGame`의 `Update → Late_Update → Render`를 반복한다.
2. `CMainGame`은 싱글턴 매니저들을 조정하고, `CStageManager`가 현재 씬을 구동한다.
3. 각 `CStage`는 `OBJID`별 오브젝트 리스트를 가지며 공통 생명주기로 갱신·삭제·렌더링한다.
4. 게임 오브젝트는 `CObj` 상속 계층과 선택적 `CColider`·`CGravity` 컴포넌트를 함께 사용한다.
5. 에디터가 생성한 `Data/*.dat` 바이너리를 런타임이 읽어 지형, 라인, 상호작용 오브젝트를 구성한다.

```mermaid
flowchart TD
    Entry["WinAPI wWinMain"] --> Main["CMainGame<br/>게임 루프 조정"]
    Main --> Services["싱글턴 매니저 계층"]
    Services --> StageMgr["CStageManager"]
    StageMgr --> Stage["현재 CStage"]
    Stage --> Groups["OBJID별 list&lt;CObj*&gt;"]
    Groups --> Objects["플레이어 · 몬스터 · 무기 · UI · 트리거"]
    Objects --> Components["CColider / CGravity"]

    Editor["Editor.exe"] --> Data["Data/*.dat"]
    Data --> Stage
    Images["Image/*.bmp"] --> BmpMgr["CBmpMgr"]
    Sounds["Sound/*"] --> SoundMgr["CSoundMgr / FMOD"]
    BmpMgr --> Objects
    SoundMgr --> Objects
    Save["Save/*.dat"] <--> SaveMgr["CSaveMgr"]
    SaveMgr --> Services
```

## 2. 최상위 디렉터리 구조

```text
Winapi-Momodora/
├─ DefaultWindow.sln       # 게임과 에디터 프로젝트를 함께 포함하는 솔루션
├─ Editor.sln              # 에디터 단독 솔루션
├─ DefaultWindow/          # 실제 게임 런타임 소스
├─ Editor/                 # 지형·라인·상호작용 배치 에디터 소스
├─ Data/                   # 에디터가 생성하고 게임이 읽는 스테이지 바이너리
├─ Image/                  # 맵, 캐릭터, 몬스터, UI, 이펙트 BMP 리소스
├─ Sound/                  # BGM 및 효과음 리소스
├─ Save/                   # 플레이 세이브 바이너리
├─ SDK/                    # FMOD 링크 라이브러리
├─ ReadmeImg/              # README용 이미지
└─ Debug/, x64/, .vs/      # 빌드 및 IDE 산출물
```

### 실행 프로젝트

| 프로젝트 | 역할 | 진입점 |
|---|---|---|
| `DefaultWindow` | 800×600 게임 클라이언트 | `DefaultWindow/DefaultWindow.cpp` |
| `Editor` | 스테이지 데이터 제작 도구 | `Editor/Editor.cpp` |

두 프로젝트는 각각 독립 실행 파일이며, 공용 정적 라이브러리를 링크하지 않는다. 대신 `Define.h`, `struct.h`, 오브젝트·매니저 구현의 일부를 양쪽 프로젝트가 별도로 보유한다. 따라서 두 프로젝트 사이의 실질적인 계약은 **동일한 열거형 값과 바이너리 레코드 레이아웃**이다.

## 3. 기술 및 빌드 구성

| 영역 | 사용 기술 |
|---|---|
| 플랫폼 | Windows 10 SDK, Win32 API |
| 언어 | C++ / Unicode 문자 집합 |
| 그래픽 | GDI, GDI+, `Msimg32.lib`의 `AlphaBlend`·`TransparentBlt` |
| 오디오 | FMOD, `SDK/fmodL_vc.lib`, 실행 시 FMOD DLL |
| 빌드 | Visual Studio C++ 프로젝트, 구성에 따라 v142/v143 도구 집합 |
| 화면 | `WINCX = 800`, `WINCY = 600` |
| 시간 | `QueryPerformanceCounter` 기반 프레임 델타 타임 |

게임은 엔진이나 외부 프레임워크 없이 창 생성, 입력 폴링, 메모리 DC, 비트맵 로딩, 충돌, 씬, UI, 저장을 직접 관리한다.

## 4. 런타임 부팅과 메인 루프

### 초기화 순서

`DefaultWindow.cpp`의 `wWinMain`은 창과 GDI+를 초기화한 뒤 스택에 `CMainGame`을 생성한다. `CMainGame::Initialize`의 순서는 다음과 같다.

```text
CBmpMgr::Load             이미지 전체를 키 기반으로 선로딩
CTimeManager::Initialize  고해상도 타이머 초기화
CStageManager::Initialize 모든 씬 객체 생성, LOGO 씬 진입
CSoundMgr::Init           FMOD 시스템과 Sound/ 하위 파일 로드
CInventoryMgr::Initialize 인벤토리 UI 구성
CUIMgr::Initialize        HUD, 메뉴, 세이브 슬롯 등 전역 UI 구성
CSaveMgr::Initialize      3개 세이브 슬롯용 메모리 준비
CGameMgr::Initialize      전역 게임 상태 준비
```

이미지와 인벤토리가 UI보다 먼저 초기화되는 이유는 UI 생성 중 비트맵 키와 인벤토리 객체를 즉시 참조하기 때문이다. 이 프로젝트에서는 **매니저 초기화 순서가 의존성 주입 역할까지 수행**한다.

### 프레임 순서

메시지가 없을 때만 한 프레임을 실행하는 `PeekMessage` 기반 게임 루프이다.

```mermaid
sequenceDiagram
    participant Loop as WinAPI Loop
    participant Main as CMainGame
    participant Time as CTimeManager
    participant Game as CGameMgr
    participant Stage as CStageManager
    participant Col as CColiderMgr
    participant UI as CUIMgr
    participant Key as CKeyMgr

    Loop->>Main: Update()
    Main->>Time: Update()
    Main->>Game: Update()
    alt 메뉴가 닫혀 있음
        Main->>Stage: Update()
        Note over Stage: 현재 Stage의 Update + Late_Update
        Main->>Col: Update()
    end
    Main->>UI: Update()
    Main->>Main: CScrollMgr::Update()
    Loop->>Main: Late_Update()
    Main->>Key: Update()
    Loop->>Main: Render()
```

세부 프레임 정책은 다음과 같다.

- 입력은 `GetAsyncKeyState`로 조회하고, 프레임 마지막에 `CKeyMgr`가 이전 키 상태를 갱신해 `Down`, `Pressing`, `Up`을 구분한다.
- 메뉴가 열리면 스테이지 갱신과 충돌 검사를 멈추고 UI만 계속 갱신한다.
- 히트 스톱 중에는 `CStage`가 플레이어·몬스터 그룹의 `Update`와 `Late_Update`를 일시 중지한다.
- `CObj::Update()`가 `DEAD`를 반환하면 해당 스테이지 리스트에서 즉시 삭제한다.

## 5. 상위 런타임 계층

```text
wWinMain
└─ CMainGame                         프레임 전체 조정자
   ├─ CTimeManager                   델타 타임/FPS
   ├─ CGameMgr                       메뉴, 히트 스톱, 재시작
   ├─ CStageManager                  씬 생성·전환·페이드·진행 플래그
   │  └─ CStage                      현재 씬과 OBJID 그룹
   │     └─ CObj                     실제 게임 오브젝트
   ├─ CColiderMgr                    그룹 간 충돌 이벤트
   ├─ CUIMgr                         전역 HUD/메뉴/화면 효과
   ├─ CInventoryMgr                  인벤토리, 장착 아이템, 코인
   ├─ CSaveMgr                       게임/이벤트/인벤토리 직렬화
   ├─ CBmpMgr                        비트맵 키 저장소
   ├─ CSoundMgr                      FMOD 사운드 저장소와 채널
   ├─ CScrollMgr                     카메라 스크롤/셰이크
   ├─ CLineMgr                       바닥선·경사·사다리 판정
   ├─ CGroundMgr                     스테이지별 지형 오브젝트
   ├─ CInteractableMgr               배치형 상호작용 오브젝트
   └─ CDropMgr                       코인 드롭 생성
```

### 주요 매니저 책임

| 매니저 | 핵심 상태 | 책임 |
|---|---|---|
| `CStageManager` | 씬 배열, 현재 씬, 공유 플레이어/무기, 이벤트 플래그 | 씬 진입·퇴장, 페이드, 재시작, 플레이어 지속성 |
| `CGameMgr` | 메뉴/히트 스톱/재시작 플래그 | 전역 일시 정지 성격의 게임 상태 처리 |
| `CColiderMgr` | 그룹 비트마스크, 충돌 쌍 이력 맵 | 선택된 `OBJID` 그룹 사이의 AABB 검사와 Enter/Stay/Exit 발생 |
| `CBmpMgr` | 이미지 키 → `CMyBmp*` 맵 | 모든 BMP를 메모리 DC에 선로딩하고 객체에 HDC 제공 |
| `CSoundMgr` | 사운드 키 맵, FMOD 채널 배열 | `Sound/` 재귀 로드, 효과음/BGM 재생 및 볼륨 제어 |
| `CUIMgr` | HUD와 메뉴 UI 포인터 | HP, 보스 HP, 코인, 빠른 슬롯, 피격/사망/세이브 UI 조정 |
| `CInventoryMgr` | 인벤토리 UI, 아이템 벡터, 코인 | 획득·장착·사용·세이브 연동 |
| `CSaveMgr` | 3개 `SAVEDATA`, 슬롯 이름 | 플레이 상태와 진행 이벤트를 파일로 저장·복원 |
| `CScrollMgr` | 월드 스크롤, 한계, 잠금, 흔들림 오프셋 | 월드→화면 좌표 변환에 쓰이는 카메라 상태 관리 |
| `CLineMgr` | 현재 스테이지의 `CLine` 목록 | 바닥선 보정, 경사면과 수직 사다리 판정, 디버그 렌더링 |
| `CGroundMgr` | 씬별 `CGround` 목록 | `GroundN.dat`을 지형 충돌 오브젝트로 변환 |
| `CInteractableMgr` | 씬별 상호작용 목록 | `InteractiveN.dat`을 상자·수정·점프 패드·엘리베이터로 변환 |
| `CDropMgr` | 별도 지속 상태 없음 | 몬스터 위치에 `CCoin`을 만들어 현재 씬에 등록 |

대부분의 매니저는 `Get_Instance`/`Destroy_Instance` 형태의 지연 생성 싱글턴이다. 실제 종료 시 `CMainGame::Release`가 이들을 명시적으로 파괴한다.

## 6. 씬 시스템

### 씬 구성

`CStageManager`는 시작 시 모든 `CStage` 파생 객체를 생성해 `STAGE_TYPE` 인덱스 배열에 보관한다.

- 프론트엔드: `CLogo`, `CMenu`, `CSelectMenu`
- 플레이 구간: `CStage1` ~ `CStage12`, `CStage2_Under`, `CStage9_Left`, `CStage9_Right`
- 특수 구간: `CDeadMenu`, `CEndStage`

`CStage`는 `list<CObj*> m_arrObj[OBJ_END]`를 소유하고 `OBJID` 순서대로 전체 오브젝트를 갱신·렌더링한다. 파생 스테이지의 전형적인 `Enter`는 다음 패턴을 따른다.

1. 맵 이미지 키와 카메라 최대 범위를 설정한다.
2. `GroundN.dat`, `LineN.dat`, 필요 시 `InteractiveN.dat`을 로드한다.
3. `CStageManager`가 보관한 기존 플레이어와 근접 무기 벡터를 현재 스테이지에 다시 등록한다.
4. 이전 스테이지에 따라 플레이어 진입 위치와 초기 스크롤을 정한다.
5. 몬스터, 포탈, 트리거, NPC 등 스테이지 고유 객체를 생성한다.
6. `Set_DefaultCollision`으로 이번 스테이지의 충돌 그룹을 활성화한다.

`Exit`에서는 임시 객체를 정리하고 충돌 그룹 비트마스크를 리셋한다. 플레이어와 플레이어가 소유한 근접 무기는 씬 사이에서 유지된다.

### 전체 진행 흐름

```mermaid
flowchart LR
    Logo["LOGO"] --> Menu["MENU"] --> Select["SELECTMENU"] --> S1["STAGE1"]
    S1 <--> S2["STAGE2"]
    S2 <--> SU["STAGE2_UNDER"]
    S2 <--> S3["STAGE3"]
    S3 <--> S4["STAGE4"]
    S4 <--> S5["STAGE5"]
    S5 <--> S6["STAGE6"]
    S6 <--> S7["STAGE7"]
    S7 --> S8["STAGE8"] --> S9["STAGE9"]
    S9 <--> SL["STAGE9_LEFT"]
    S9 <--> SR["STAGE9_RIGHT"]
    SR <--> S10["STAGE10"]
    S10 <--> S11["STAGE11"]
    S11 --> S12["STAGE12 / Boss"]
    S12 --> Ending["ENDSCENE"]
    S1 -. "플레이어 사망" .-> Death["DEATHMENU"]
    S12 -. "플레이어 사망" .-> Death
    Death --> S1
    Death --> Menu
```

점선으로 표시한 사망 전이는 어느 플레이 스테이지에서도 발생할 수 있다. 포탈은 `CPortal`이 플레이어 충돌을 감지해 `CStageManager::SetChangeScene`을 호출하며, 실제 전환은 페이드아웃 완료 후 수행된다.

### 플레이어 공유 방식

플레이어는 `CStageManager::m_pPlayer`에 보관된다. 최초 `CStage1` 진입에서 한 번 생성되고, 이후 각 스테이지가 같은 포인터를 자신의 `OBJ_PLAYER` 리스트에 등록한다. `CPlayer`가 소유한 네 개의 `CSlash`도 벡터 포인터를 통해 새 스테이지의 `OBJ_WEAPON` 그룹에 재등록된다.

이 방식 덕분에 HP, 상태, 인벤토리 소유자 연결은 씬 전환에도 유지된다. 반면 소유권이 스테이지와 매니저 사이에 분산되어 있으므로, `DeleteAll`, `DeletePlayer`, 스테이지 소멸자가 특정 그룹을 삭제하지 않도록 예외 처리한다.

## 7. 게임 오브젝트 모델

### 상속 구조

```text
CObj                                      공통 위치/크기/속도/애니메이션/생명주기
├─ CActor                                 월드에 존재하는 렌더링 객체의 얇은 기반
│  ├─ CCharacter                          HP, 공격 정보, 피격/무적 시간
│  │  ├─ CPlayer                          입력 기반 상태 머신
│  │  ├─ CMonster                         몬스터 공통 인지·공격 범위
│  │  │  ├─ CM_JUMP
│  │  │  ├─ CM_POISION
│  │  │  ├─ CM_SHIELD
│  │  │  ├─ CM_STAFF
│  │  │  ├─ CM_BigMonk
│  │  │  └─ CM_Fennel                    보스/2페이즈
│  │  └─ CNPC
│  │     └─ CCat
│  ├─ CWeapon
│  │  ├─ CSlash, CArrow, CBomb, CKnife, CStaff, CShield ...
│  │  └─ 보스/몬스터 전용 무기
│  ├─ CInteractable
│  │  ├─ CChest, CCrystal, CJumpPad, CElevator
│  ├─ CItem
│  │  ├─ CCoin, CFlower
│  ├─ CParticle
│  │  └─ 피격/차지/아이템/잔상 파티클
│  └─ CPortal, CGround, CStatue, CGateWay ...
├─ CUI
│  ├─ 체력바, 메뉴, 인벤토리, 슬롯, 대화, 패널, 화면 효과
└─ 트리거/기타
   ├─ CSaveTrigger, CUITrigger, CScrollTrigger
   ├─ CDeadTrigger, CLadderTrigger, CHitTrigger
   └─ CMovingTile

CComponent                                CObj가 선택적으로 소유
├─ CColider                               AABB 충돌체
└─ CGravity                               중력·라인 착지·사다리 판정
```

`CObj`의 공통 인터페이스는 다음과 같다.

```cpp
Initialize();
Update();          // NOEVENT 또는 DEAD 반환
Late_Update();     // 콜라이더/중력/후처리
Render(HDC);
Release();
```

`CObj`는 위치, 크기, 이동 방향, 속도, 타깃, 사각형, 애니메이션 `FRAME`, 사망 플래그를 제공한다. 파생 객체는 필요할 때 `CreateColider()`와 `CreateGravity()`를 호출해 컴포넌트를 붙인다.

### 생성 패턴

- 스테이지 고유 객체는 각 `CStageN::Enter`에서 직접 `new`하거나 `CAbstractFactory<T>`로 생성한다.
- 팩터리는 생성 직후 `Initialize`, 위치 지정, 현재 씬의 적절한 `OBJID` 그룹 등록까지 묶는다.
- 화살, 코인, 파티클 같은 단기 객체는 전투나 드롭 이벤트 중 현재 씬에 동적으로 추가된다.
- 오브젝트는 `Update`에서 `DEAD`를 반환하거나 `Set_Dead()`를 호출해 지연 삭제된다.

## 8. 플레이어와 전투 상태 머신

`CPlayer`는 하나의 큰 열거형 상태 머신으로 이동, 전투, 상호작용, 컷신을 통합한다.

| 상태 범주 | 대표 상태 |
|---|---|
| 이동 | `IDLE`, `TURN`, `WALK`, `BREAK`, `JUMP`, `FALLING`, `LAND`, `ROLL` |
| 자세/사다리 | `CROUCH`, `LADDER_ENTER`, `LADDER_IDLE`, `LADDER_UP`, `LADDER_DOWN`, `LADDER_OUT` |
| 근접/원거리 | `ATTACK1~3`, `JUMP_ATTACK`, `BOW`, `JUMP_BOW`, `CROUCH_BOW` |
| 피격/아이템 | `HIT`, `USE`, `DEATH`, `DEATH_END` |
| 이벤트 | `TALK_*`, `SAVE_*`, `PRAY_*`, 엔딩 관련 상태 |

상태 처리는 네 단계로 나뉜다.

1. `Key_Input`이 입력과 현재 제약을 보고 다음 상태를 선택한다.
2. `State_Enter`가 상태가 바뀐 순간 한 번 필요한 처리를 한다.
3. `Set_State_After_Time`이 프레임 번호와 시간에 맞춰 공격 판정, 이동, 다음 상태를 결정한다.
4. `Motion_Change`가 상태·방향에 맞는 스프라이트 프레임 범위를 설정한다.

전투는 애니메이션 프레임과 무기 콜라이더를 동기화한다.

- 근접 공격: 플레이어가 네 개의 `CSlash`를 미리 소유하고, 콤보 단계의 특정 프레임에 하나를 활성화한다.
- 활 공격: 발사 시 `CArrow`를 현재 씬에 생성하며, 최대 차지 시 세 방향으로 생성한다.
- 피격: `CCharacter::GetHit`이 무기 또는 캐릭터 공격력으로 HP를 차감한다.
- 연출: 공격 프레임에서 히트 스톱, 피격 시 카메라 셰이크·피격 UI·사운드를 함께 요청한다.
- 시간 제어: 재사용 가능한 `Alarm`은 지연 콜백, `Timer`는 임계 시간 확인, `STATETIME`은 개별 상태 지속 시간에 사용된다.

몬스터들도 같은 방식의 개별 상태 머신을 갖는다. 일반 몬스터는 인지 거리와 공격 거리를 기준으로 상태를 바꾸며, `CM_Fennel`은 인트로, 다수의 공격 패턴, 페이즈 전환, 보스 HP UI, 엔딩 전환까지 담당한다.

## 9. 충돌과 물리 흐름

### 오브젝트 그룹 충돌

`CColiderMgr`는 모든 그룹을 무조건 비교하지 않는다. 스테이지 진입 시 `CheckGroup(left, right)`로 켠 조합만 비트마스크에 기록한다. 기본 조합에는 다음이 포함된다.

- 플레이어 ↔ 몬스터, 포탈, 지형, 트리거, 아이템, 상호작용
- 플레이어 무기/화살 ↔ 몬스터, 방패, 상호작용, 지형
- 몬스터 무기 ↔ 플레이어, 지형, 플레이어 무기/화살
- 코인 ↔ 플레이어, 지형, 벽

검사는 축 정렬 사각형(AABB)의 중심 거리와 반크기 합을 비교한다. 콜라이더 ID 쌍마다 이전 프레임의 충돌 여부를 저장해 아래 세 이벤트를 구분한다.

```text
비충돌 → 충돌 : OnCollisionEnter
충돌   → 충돌 : OnCollision
충돌   → 해제 : OnCollisionExit
```

`CColider`는 이벤트를 자신의 `m_pOwner`인 `CObj`에 다시 전달한다. 이 덕분에 포탈, 상자, 세이브 포인트, NPC, 무기 등은 같은 충돌 시스템을 사용하면서 각자 다른 반응을 구현한다.

### 중력과 라인 충돌

`CGravity::Late_Update`는 델타 타임 기반 속도에 `GRAVITY`를 적용한다. 착지 판정은 `CLineMgr::Collision_Line`이 현재 X 좌표에서 선분의 Y를 계산하고 오브젝트 위치를 보정하는 방식이다.

라인 데이터는 일반 바닥뿐 아니라 기울기가 큰 수직선의 사다리 판정에도 사용된다. 플레이어는 사다리 근처에서 입력이 들어오면 중력 처리를 잠시 중단하고 사다리 상태 머신으로 전환한다. `CGround` 오브젝트의 AABB 충돌은 벽·바닥·특수 지형의 별도 충돌 반응에 사용된다.

## 10. 렌더링 파이프라인

이 프로젝트는 GDI 메모리 DC를 이용한 소프트웨어식 2D 렌더링 구조이다.

```mermaid
flowchart LR
    GroundDC["Ground DC<br/>빈 프레임 배경"] -->|BitBlt| BackDC["Back DC<br/>백 버퍼"]
    Map["현재 스테이지 맵"] -->|스크롤 적용| BackDC
    Obj["OBJID 순서의 CObj"] -->|TransparentBlt / StretchBlt| BackDC
    Debug["라인·콜라이더 디버그"] --> BackDC
    UI["HUD / 메뉴 / 화면 효과"] -->|BitBlt / AlphaBlend| BackDC
    Fade["씬 페이드"] -->|AlphaBlend| BackDC
    BackDC -->|최종 BitBlt| Window["윈도우 HDC"]
```

주요 구성 요소는 다음과 같다.

- `CMyBmp`: BMP를 `HBITMAP`으로 읽고 호환 메모리 DC에 선택한다.
- `CBmpMgr`: 이미지 경로를 논리 키(`Player_Right`, `BossHP_0`, `Stage map key` 등)에 연결한다.
- `CStage::Render_Map`: 카메라 스크롤을 더해 현재 맵을 출력한다.
- 개별 `CObj::Render`: 스프라이트 시트의 현재 `FRAME`을 잘라 투명색과 함께 출력한다.
- `CUIMgr::Render`: 월드 렌더 뒤 화면 좌표계의 HUD와 메뉴를 출력한다.
- `CStageManager::FadeIn/FadeOut`: 전체 화면 DC를 알파 블렌딩한다.

디버그 빌드에서 `C` 키로 `bColRender`를 토글하면 콜라이더와 라인, 좌표를 확인할 수 있다.

## 11. UI, 인벤토리, 상호작용

### 전역 UI

`CUIMgr`가 다음 UI를 한 번 생성해 계속 보유한다.

- 플레이어 HP, 보스 HP
- 빠른 아이템 슬롯과 코인 표시
- 일시 메뉴와 인벤토리 진입점
- 피격 화면, 사망 화면
- 세이브 슬롯 선택 UI와 세이브 완료 알림

`Shift`로 메뉴를 열면 `CGameMgr`가 월드 갱신을 멈춘다. `CGameMenu`는 선택된 하위 UI에 갱신과 렌더를 위임하며, 현재 구현에서 핵심 하위 메뉴는 `CInventory`이다.

### 인벤토리

`CInventoryMgr`는 화면 객체인 `CInventory`와 진행 데이터인 두 `vector<ITMINFO>`를 함께 관리한다.

- 획득 아이템은 아이템 리스트에 추가된다.
- 장착 아이템은 슬롯 그리드와 빠른 슬롯 UI에 연결된다.
- 아이템의 `m_pOwner`는 현재 공유 플레이어로 다시 설정된다.
- 코인 수는 별도 정수로 관리되며 UI와 세이브가 이를 참조한다.

### 월드 상호작용

상호작용은 별도 메시지 버스가 아니라 충돌 콜백과 상태 플래그로 연결된다.

| 객체 | 입력/충돌 결과 |
|---|---|
| `CPortal` | 플레이어 진입 시 다음 씬과 페이드 전환 요청 |
| `CChest` | 플레이어 무기에 맞으면 열리고 코인 드롭 |
| `CCrystal` | 화살 피격 시 이동 타일 등 스테이지 기믹 작동 |
| `CJumpPad` | 플레이어를 위로 발사 |
| `CElevator` | 플레이어 충돌 상태에 따라 운반·이동 |
| `CCat` | 메시지/대화 UI와 플레이어 `TALK` 상태 연결 |
| `CSaveTrigger` | 안내 UI, 플레이어 `SAVE` 상태, `CSaveMenu` 연결 |
| `CUITrigger` | 튜토리얼 패널 표시/해제 |

## 12. 저장 및 불러오기

```mermaid
flowchart LR
    Trigger["CSaveTrigger"] --> Menu["CSaveMenu"] --> SaveMgr["CSaveMgr"]
    SaveMgr --> Core["SAVEDATA<br/>시간·씬·HP·코인"]
    SaveMgr --> Event["EVENTDATA<br/>획득·처치·개방 플래그"]
    SaveMgr --> Inven["CInventoryMgr<br/>획득/장착 아이템"]
    Core --> File["Save/SaveN.dat"]
    Event --> File
    Inven --> File
    File --> Select["CSelectSlot / CSelectMenu"]
    Select --> StageMgr["저장된 STAGE_TYPE으로 진입"]
```

세이브 파일은 Win32 `CreateFile`, `ReadFile`, `WriteFile`을 사용하는 자체 바이너리 포맷이다. 저장 순서는 다음과 같다.

1. 저장 시각 문자열 길이와 UTF-16 문자열
2. 현재 `STAGE_TYPE`, 플레이어 HP, 코인 수
3. 꽃 획득, 특정 몬스터 처치, 스테이지 개방 이벤트 플래그
4. 획득 아이템 수와 각 아이템의 이름·유형·HP 값
5. 장착 아이템 수와 각 아이템의 이름·유형·HP 값

로드 시 이벤트 데이터는 `CStageManager`의 진행 플래그에, 인벤토리 데이터는 `CInventoryMgr`에 적용된다. 세이브 선택 화면은 파일에서 저장 시간을 먼저 읽어 슬롯에 표시하고, 최종 선택 후 새 게임이면 `STAGE1`, 기존 세이브이면 저장된 씬으로 전환한다.

## 13. 에디터와 데이터 파이프라인

`Editor`는 런타임과 같은 WinAPI 루프·GDI 렌더·싱글턴 매니저 패턴을 축소해서 사용한다. 실제 `CStage` 객체를 구동하기보다는 `CStageManager`가 현재 스테이지 번호와 편집 모드를 관리하고 다음 세 매니저를 직접 호출한다.

| 편집 모드 | 담당 매니저 | 편집 결과 |
|---|---|---|
| 지형 사각형 | `CGroundMgr` | `GroundN.dat` |
| 바닥/경사/사다리 선분 | `CLineMgr` | `LineN.dat` |
| 상자/수정/점프 패드/엘리베이터 | `CInteractableMgr` | `InteractiveN.dat` |

에디터의 핵심 조작 흐름은 다음과 같다.

- `Q`: 지형 → 라인 → 상호작용 배치 모드 순환
- `A` / `D`: 편집할 스테이지 번호 변경
- 방향키: 큰 맵을 보기 위한 스크롤 이동
- 지형 모드: 마우스 드래그로 사각형 생성
- 라인 모드: 연속 클릭으로 선분 생성, `Shift`로 수평 고정, `Ctrl`로 새 시작점
- 상호작용 모드: `1~4`로 타입 선택 후 클릭 배치
- 각 모드의 `S`: 현재 스테이지 데이터를 바이너리 파일로 저장

### 데이터 계약

| 파일 | 레코드 레이아웃 | 런타임 소비자 |
|---|---|---|
| `GroundN.dat` | 위치 `Vec2` + 크기 `Vec2` (4개의 `float`; 런타임에서는 `INFO`로 읽음) | `CGroundMgr::Load_Data` |
| `LineN.dat` | 좌·우 `LINEPOINT`를 가진 `LINE` | `CLineMgr::Load_Data` |
| `InteractiveN.dat` | `INTERACTIVE_TYPE` + 위치 `Vec2` | `CInteractableMgr::Load_Data` |

에디터의 `STAGE_TYPE::STAGE1`은 인덱스 0부터 시작하지만 게임 런타임 열거형 앞에는 `LOGO`, `MENU`가 있다. 파일명 생성 시 에디터는 인덱스에 1을 더하고, 런타임은 인덱스에서 1을 빼서 `Ground1`, `Line1` 등이 같은 플레이 스테이지를 가리키도록 맞춘다.

```mermaid
flowchart LR
    Edit["Editor에서 배치"] --> Serialize["Win32 WriteFile"] --> Dat["Data/*N.dat"]
    Dat --> Deserialize["게임의 Load_Data"]
    Deserialize --> Ground["CGround 객체"]
    Deserialize --> Line["CLine 객체"]
    Deserialize --> Interactive["CInteractable 파생 객체"]
    Ground --> StageGroup["현재 CStage의 OBJID 그룹"]
    Interactive --> StageGroup
    Line --> Gravity["CGravity의 착지/사다리 판정"]
```

## 14. 리소스 경로와 로딩 규칙

### 이미지

`Image/`는 `Map`, `Player`, `Monster`, `Weapon`, `Interactive`, `Item`, `Effect`, `UI`, `Menu`, `Logo` 등 기능별로 나뉜다. 게임 시작 시 `CBmpMgr::Load`가 대부분의 이미지를 미리 로드한다.

객체는 파일 경로를 직접 알기보다 `CBmpMgr::Find_Image(key)`로 HDC를 받아 사용한다. 애니메이션은 방향별 스프라이트 시트와 `FRAME`의 위치·크기·시작/끝 프레임·속도를 조합한다.

### 사운드

`CSoundMgr`는 `Sound/`를 재귀 순회해 상대 경로를 키로 저장한다. 효과음은 여러 `CHANNELID`에 재생하고, BGM 채널은 반복 모드로 설정한다. 스테이지 진입, UI, 공격, 피격, 이동, 보스 이벤트가 모두 이 매니저를 공유한다.

### 상대 경로

소스 전반에서 `../Image`, `../Sound`, `../Data`, `../Save` 형식의 상대 경로를 사용한다. 따라서 실행 파일의 작업 디렉터리가 프로젝트 디렉터리 구조와 맞아야 리소스와 데이터가 정상적으로 로드된다.

## 15. 소유권과 생명주기

현재 구조를 이해할 때 가장 중요한 포인터 소유 관계는 다음과 같다.

| 소유자 | 주로 소유하는 대상 | 비고 |
|---|---|---|
| `CMainGame` | 직접 소유보다 매니저 수명 조정 | 종료 시 모든 싱글턴 파괴 |
| `CStageManager` | 모든 `CStage`, 공유 `CPlayer` | 플레이어는 씬 전환 중 유지 |
| `CStage` | `OBJID` 그룹의 스테이지 임시 객체 | 공유 그룹은 삭제 예외 처리 |
| `CPlayer` | 근접 무기 벡터, 차지/아이템 파티클 | 스테이지는 무기 포인터만 재등록 |
| `CObj` | 자신의 `CColider`, `CGravity` | 객체 소멸자에서 함께 삭제 |
| `CGroundMgr` | 스테이지별 지형 객체 | `CStage`에는 포인터 목록이 복사됨 |
| `CInteractableMgr` | 데이터로 로드한 상호작용 객체 | 필요한 스테이지가 목록을 등록 |
| `CUIMgr` | 전역 HUD/메뉴 UI | 씬과 독립적으로 유지 |
| `CInventoryMgr` | 인벤토리 UI와 아이템 진행 데이터 | 플레이어 포인터는 비소유 참조 |
| `CBmpMgr` | `CMyBmp`와 GDI 리소스 | 게임 전체에서 HDC를 공유 |

스마트 포인터 대신 원시 포인터와 수동 `Safe_Delete`를 사용한다. 따라서 새 기능을 넣을 때는 **누가 생성하고, 어느 리스트에 등록하며, 씬 전환과 종료 중 누가 삭제하는지**를 먼저 정해야 한다.

## 16. 아키텍처의 특징과 확장 시 주의점

### 잘 드러나는 장점

- 메인 루프, 씬, 오브젝트 생명주기가 명시적이어서 프레임 실행 경로를 추적하기 쉽다.
- `OBJID` 그룹과 충돌 비트마스크로 필요한 충돌 조합만 선택할 수 있다.
- 충돌의 Enter/Stay/Exit를 구분해 포탈, 기믹, UI 트리거를 같은 방식으로 구현한다.
- 플레이어를 씬과 분리해 스테이지 이동 중 전투·인벤토리 상태를 유지한다.
- 전용 에디터와 데이터 로딩을 통해 맵 충돌 배치를 코드에서 분리했다.
- 상태 머신, 알람, 타이머, 히트 스톱, 카메라 셰이크가 2D 액션 연출의 중심 축으로 통합되어 있다.

### 확장 시 주의할 결합 지점

- 싱글턴 간 직접 호출이 많아 초기화/파괴 순서가 바뀌면 참조가 깨질 수 있다.
- 씬, 매니저, 플레이어가 같은 원시 포인터를 공유하므로 그룹별 삭제 예외를 함께 점검해야 한다.
- 게임과 에디터가 데이터 구조를 복제하므로 `STAGE_TYPE`, `INTERACTIVE_TYPE`, `Vec2`, `INFO`, `LINE` 변경은 양쪽을 동시에 수정해야 한다.
- `Data`와 `Save` 바이너리에는 버전·헤더·스키마 식별자가 없으므로 구조체 레이아웃 변경은 기존 파일 호환성에 직접 영향을 준다.
- `CPlayer`와 각 몬스터 클래스는 입력, 상태 전이, 애니메이션, 전투, 연출을 한 클래스에 함께 담고 있어 새 상태 추가 시 여러 함수의 동기화를 확인해야 한다.
- 리소스 키와 상대 경로가 문자열로 연결되므로 파일 이동이나 키 변경 시 로더와 사용자 코드를 함께 검색해야 한다.

## 17. 기능 추가 시 수정 위치

### 새 스테이지 추가

1. 게임과 에디터의 `STAGE_TYPE` 계약을 갱신한다.
2. `CStage` 파생 클래스를 만들고 `Stages.h`와 `CStageManager::Initialize`에 등록한다.
3. `Enter`에서 맵·데이터·플레이어·무기·충돌 그룹을 구성한다.
4. 이전/다음 포탈과 플레이어 진입 위치를 설정한다.
5. 에디터로 `GroundN`, `LineN`, 필요 시 `InteractiveN` 데이터를 만든다.

### 새 게임 오브젝트 추가

1. 역할에 따라 `CActor`, `CCharacter`, `CWeapon`, `CInteractable`, `CUI` 중 기반을 고른다.
2. 공통 생명주기 다섯 함수를 구현하고 필요한 컴포넌트를 생성한다.
3. 적절한 `OBJID` 그룹에 등록한다.
4. 충돌이 필요하면 스테이지의 충돌 그룹 조합과 객체 콜백을 추가한다.
5. 이미지 키, 사운드 키, 삭제 소유자를 함께 정의한다.

### 저장 데이터 추가

1. `SAVEDATA` 또는 `EVENTDATA`에 상태를 정의한다.
2. `Make_*Data`, `Write_*Data`, `Read_*Data`, `Apply_Event`을 같은 순서로 수정한다.
3. 기존 세이브와의 호환이 필요하면 파일 버전과 마이그레이션을 먼저 도입하는 편이 안전하다.

## 18. 핵심 파일 지도

| 파일 | 읽어야 할 이유 |
|---|---|
| `DefaultWindow/DefaultWindow.cpp` | WinAPI 창 생성과 최상위 메시지/게임 루프 |
| `DefaultWindow/CMainGame.cpp` | 전체 매니저 초기화·프레임·파괴 순서 |
| `DefaultWindow/Define.h` | `OBJID`, `STAGE_TYPE`, 공통 상수와 데이터형 |
| `DefaultWindow/struct.h` | `Vec2`, 아이템, 세이브, 이벤트, 알람, 타이머 |
| `DefaultWindow/CStageManager.cpp` | 씬 목록, 전환, 페이드, 플레이어 지속성 |
| `DefaultWindow/CStage.cpp` | 오브젝트 그룹 생명주기와 기본 충돌 조합 |
| `DefaultWindow/CObj.h` | 모든 게임 오브젝트의 공통 계약 |
| `DefaultWindow/CPlayer.cpp` | 플레이어 상태 머신과 전투 흐름 |
| `DefaultWindow/CColiderMgr.cpp` | 그룹 AABB 충돌과 Enter/Stay/Exit 구현 |
| `DefaultWindow/CGravity.cpp` | 중력, 라인 착지, 사다리 진입 |
| `DefaultWindow/CBmpMgr.cpp` | 이미지 리소스 키 전체 목록 |
| `DefaultWindow/CUIMgr.cpp` | 전역 UI 구성과 표시 조건 |
| `DefaultWindow/CInventoryMgr.cpp` | 아이템/코인 진행 데이터와 저장 연계 |
| `DefaultWindow/CSaveMgr.cpp` | 세이브 파일 레이아웃과 로드 적용 흐름 |
| `Editor/CStageManager.cpp` | 편집 스테이지와 모드 전환 |
| `Editor/CGroundMgr.cpp` | 지형 사각형 편집 및 직렬화 |
| `Editor/CLineMgr.cpp` | 라인 편집 및 직렬화 |
| `Editor/CInteractableMgr.cpp` | 상호작용 오브젝트 배치 및 직렬화 |

## 19. 최종 요약

이 프로젝트의 중심은 **`CMainGame → 싱글턴 매니저 → CStageManager → CStage → OBJID별 CObj`**로 이어지는 명시적인 실행 계층이다. 객체 내부에서는 상속 기반 역할 분리와 `CColider`·`CGravity` 컴포넌트가 결합되고, 플레이어와 몬스터의 상태 머신이 전투·애니메이션·연출을 주도한다.

또한 별도 에디터가 생성한 바이너리 데이터를 런타임이 읽는 구조 덕분에 스테이지 배치가 코드와 부분적으로 분리되어 있다. 새 기능을 확장할 때는 씬 등록, 오브젝트 그룹, 충돌 조합, 리소스 키, 원시 포인터 소유권, 에디터-런타임 바이너리 계약을 하나의 변경 단위로 보는 것이 가장 중요하다.
