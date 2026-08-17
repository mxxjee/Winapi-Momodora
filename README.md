# 모모도라:달 아래의 진혼곡 모작

<p align="center">
  <img src="ReadmeImg/header.jpg" width="800"/>
</p>

## 🎮 프로젝트 소개

WinAPI 기반으로 제작한 2D 액션 메트로베니아 모작 프로젝트입니다.

WinAPI 환경에서 플레이어 이동, 점프, 공격, 차징 공격, 몬스터 전투, 인벤토리, Save / Load 시스템을 직접 구현하였습니다.

상태 기반 구조를 활용하여 플레이어의 다양한 행동을 관리하였으며, Hit Stop과 이펙트를 적용하여 2D 액션 게임의 타격감을 표현하고자 하였습니다.

---

## 📅 개발 기간

2025.06.19~2025.07.01
(약 2주)

---

## 👨‍💻 개발 인원

1명 

---

## 🛠 개발 환경

### Language
- C,C++

### SDK
- WindowsAPI(WinAPI)

### Tools
- Visual Studio 2019

---
## 📌 담당 구현 기능

- 플레이어 이동 및 액션 시스템
- 상태 기반 전투 시스템
- 콤보 공격 및 차징 공격 시스템
- 활 공격 및 투사체 시스템
- 몬스터 AI 및 보스 전투 시스템
- Hit Stop / 카메라 쉐이킹 전투 연출
- 인벤토리 및 아이템 사용 시스템
- 파일 입출력 기반 Save / Load 시스템
- 맵 에디터 및 데이터 파싱 시스템
- 세이브 포인트 / 이벤트 진행 상태 저장
---

## 🎥 시연 영상

[\[YouTube 링크\]](https://www.youtube.com/watch?v=9n5yCr9qoXs)

---

## 📷 프로젝트 이미지

|타이틀화면|인게임 스크린샷1|
|:---:|:---:|
|<img src="ReadmeImg/Title.png" width="400"/>|<img src="ReadmeImg/Ingame1.png" width="400"/>|

|인게임 스크린샷2|인게임 스크린샷3|
|:---:|:---:|
|<img src="ReadmeImg/Ingame2.png" width="400"/>|<img src="ReadmeImg/Ingame3.png" width="400"/>|




<p align="center">
  <img src="ReadmeImg/Ending.png" width="400"/><br>
  <em>엔딩 화면</em>
</p>

---

# ⭐ 주요 구현 사항

## 1. FSM 기반 플레이어 행동 제어 시스템

|점프 공격 및 이동|콤보|
|:---:|:---:|
|<img src="ReadmeImg/Player_Long.gif" width="600"/>|<img src="ReadmeImg/Combo.gif" width="400"/>|

### 개요

플레이어의 이동, 점프, 공격, 원거리 공격, 구르기, 피격, 사다리 이동, 상호작용 등 다양한 행동을 FSM 기반으로 관리했습니다.

### 주요 내용
 CPlayer가 현재 상태인 m_eCurState와 이전 상태인 m_ePreState를 관리하고, 입력 · 물리 상태 · 충돌 결과 · 애니메이션 종료 조건에 따라 다음 상태로 전환하도록 구현했습니다.

상태가 변경되면 해당 상태에 맞는 애니메이션 정보도 함께 갱신하여 플레이어의 행동과 화면에 출력되는 애니메이션이 동일한 흐름을 유지하도록 구성했습니다.



## 2. Win32 API 기반 파일 입출력 Save / Load 시스템
|세이브 슬롯|저장하기(인게임)|
|:---:|:---:|
|<img src="ReadmeImg/SaveLoad1.png" width="400"/>|<img src="ReadmeImg/SaveLoad2.png" width="400"/>|

### 개요

게임 종료 이후에도 진행 상태를 유지할 수 있도록 Win32 API 기반 Binary Save / Load 시스템을 구현했습니다.

### 주요 내용

Save 시 CStageManager, CPlayer, CInventoryMgr에서 현재 Stage, HP, Coin, Inventory, Event 상태를 수집하여 정해진 순서로 File에 기록했습니다.

문자열과 Item 목록처럼 크기가 변하는 데이터는 길이 또는 요소 개수를 먼저 저장하고, 현재 실행에서만 유효한 객체 Pointer는 Save 대상에서 제외한 뒤 Load 이후 새 객체와 다시 연결하도록 구성했습니다.



## 3. Win32 GDI AlphaBlend 기반 잔상 및 반투명 렌더링

<img src="ReadmeImg/Ingame3.png" width="500"/>

### 개요

Win32 GDI의 AlphaBlend를 이용하여 Character 형태를 유지한 반투명 Overlay와 이동 잔상, 화면 Fade 효과를 구현했습니다.

### 주요 내용

일반 Sprite는 GdiTransparentBlt()의 Color Key 방식으로 출력하고, 반투명 Effect가 필요한 경우 현재 Sprite Frame을 32bit DIBSection으로 복사한 뒤 Pixel의 Color와 Alpha를 직접 구성하여 AlphaBlend()로 합성했습니다.

---

# 💡 프로젝트 회고

WinAPI 환경에서 2D 액션 게임의 주요 기능을 직접 구현하며 게임 엔진이 내부적으로 처리하는 구조를 낮은 수준부터 경험할 수 있었습니다. 하나의 프로젝트 안에서 게임 플레이, 시스템, 렌더링 영역을 모두 구현하면서 각 기능이 서로 어떻게 연결되어 전체 게임 실행 흐름을 구성하는지도 이해할 수 있었습니다.

기능이 증가하면서 하나의 클래스가 여러 책임을 가지거나, 새로운 기능을 추가할 때 기존 코드의 여러 부분을 함께 수정해야 하는 문제가 발생했습니다. 특히 Player 행동이 늘어날수록 CPlayer 내부의 상태 전환 조건이 복잡해졌고, Save / Load 기능 역시 저장 항목이 추가될 때마다 저장과 복원 순서를 함께 관리해야 해 구조적인 관리의 중요성을 체감했습니다.

이 과정에서 기능을 정상적으로 동작시키는 것뿐 아니라 데이터와 기능의 책임을 어디에 둘 것인지, 객체와 Resource가 언제 생성되고 언제 해제되는지를 설계 단계에서 고려하는 것이 중요하다는 점을 배웠습니다. Save / Load를 구현하면서 현재 실행에서만 유효한 Pointer와 File에 저장해야 하는 데이터를 구분해야 한다는 점을 이해했고, 잔상과 반투명 렌더링을 구현하면서 Rendering 과정에서도 Memory와 Resource의 생명주기를 명확하게 관리해야 한다는 점을 경험했습니다.

---


# 🔗 링크

- Notion : [바로가기](https://www.notion.so/7c22e3fb387b83d8bd26011e7759aa65?source=copy_link)
