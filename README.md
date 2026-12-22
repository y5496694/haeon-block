# 해온 블럭

**[해온 크래프트](https://aiedue.ddns.net/haeon-craft/)** · [개발 소스와 실행법](craft/README.md) · [조립과 수리](craft/PARTS.md) · [크래프트 Windows 서버팩](https://github.com/y5496694/haeon-block-server/releases/download/craft-v1.2.0/HaeonCraft-Server-Windows-x64.zip)

[웹에서 바로 플레이](https://aiedue.ddns.net/haeon-block/) · [Windows 게임과 개발 키트](https://github.com/y5496694/haeon-block/releases/latest) · [조작법과 물리 규칙](docs/blocks.md) · [AI 에이전트 스킬](.agents/skills/haeon-blocks/SKILL.md)

해온 블럭은 블록을 조립하고 전선을 연결해 자동차, 헬기, 모터보트를 만드는 3D 물리 샌드박스입니다. [해온 네이티브](https://github.com/y5496694/haeon-native) 기반의 C++ 시뮬레이션을 Windows와 WebAssembly에서 함께 실행합니다.

![해온 블럭에서 조립체를 들고 배치 위치를 맞추는 장면](docs/blocks-hand.png)

## 플레이 모드

| 시작 화면 | 할 수 있는 일 |
| --- | --- |
| 서바이벌 | 불시착 지점에서 자원을 모아 작업대와 자동화 설비를 만들고, 마을 의뢰로 블록 코인과 목걸이 조각을 모읍니다. |
| 창의 모드 | 망치로 부품을 꺼내 차량과 잠수함, 전동 열차, 우주선을 조립하고 시험합니다. |
| 멀티 생존 | 같은 PC에서 실행한 서버에 연결해 공동으로 건설하고, 탈것에 동승하거나 다른 탐험가와 거래하고 전투합니다. |

**Tab**으로 가방과 방어구를, **M**으로 지도를 엽니다. 생존 모드에서는 **K**로 의뢰를 확인하세요. 터치 화면에서는 단축바 옆 점 세 개를 눌러 가방을 열고 미니맵 아래의 책을 길게 눌러 의뢰를 봅니다.

[해저 마을과 잠수함](docs/survival-room.md#잠수함-조립과-잠항) · [지하 도시](docs/survival-room.md#지하-도시-호박등시) · [공중 도시와 정기 헬기](docs/survival-room.md#공중-도시와-왕복-헬기) · [우주 상선과 화물 운송](docs/survival-room.md#광산-화물을-우주-상선에-납품하기) · [멀티 서버 실행](#로컬-멀티-생존-서버)

## 병정 레이드

창의 모드 스폰 지점에서 왼쪽 앞을 보면 빨간 자동차 옆에 병정 얼굴이 그려진 황금별이 떠 있습니다. 별 아래의 컨트롤러에 다가가 **E**를 누르면 현재 살아 있는 병정이 모두 추격합니다. 같은 곳에서 **E**를 다시 누르면 레이드가 끝나고 성채에 일반 순찰대가 돌아옵니다.

병정을 모두 쓰러뜨리면 **10초 뒤** 별이 한 단계 올라가고 성문 쪽에서 다음 부대가 출발합니다. 별 아래에는 남은 병정 수와 증원까지 남은 시간이 차례로 표시됩니다. [단계별 병종과 차량 공략](docs/blocks.md#병정-레이드)을 확인하세요.

레이드 중 [미니맵](docs/blocks.md#미니맵으로-병정-찾기)에 보병은 빨간 점으로, 돌격차와 헬기는 노란 아이콘으로 표시됩니다. 병정이 한두 명 남으면 벽 뒤에 있어도 머리 위에 빨간 역삼각형과 거리가 뜹니다.

망치로 [연료통](docs/blocks.md#연료통-연쇄-폭발)을 놓고 총이나 바주카로 맞히면 폭발합니다. 반경 10m 안에 노출된 다른 연료통도 차례로 터집니다. 자동차나 헬기에 결합한 통을 맞히면 차체의 연결이 풀리고 부품이 날아갑니다. 레이드 돌격차와 헬기가 폭발하면 운전병과 조종사를 포함한 탑승자 전원이 피해를 입습니다.

PC에서는 **F11** 또는 **Esc 메뉴의 전체화면**으로 전환합니다. 창 모드로 돌아가려면 F11을 한 번 더 누르세요.

레이드 중 사망하면 추격이 끝납니다. 결과창에서 도달 단계, 누적 처치 수와 최고 기록을 확인하세요. 같은 단계에서는 처치 수가 많을수록 높은 기록입니다. [최고 기록은 자동 저장됩니다.](docs/blocks.md#레이드-종료와-최고-기록)

![병정 레이드 7단계에서 돌격차와 헬기가 성채를 떠나 접근하는 모습](docs/blocks-raid.png)

## 북문 성채

작업장에서 **K**를 누르면 북쪽 성문 앞 도로로 이동합니다. 성에는 본성, 네 채의 건물과 여섯 개의 탑이 있고, 블록칼 병정 6명과 블록건 병정 6명이 순찰합니다. 성벽과 건물은 공격을 막아 줍니다. 성벽을 집중 사격하면 맞은 구간에 길이 열립니다.

![성문에서 블록건 병정과 교전하는 모습](docs/blocks-castle.png)

| 조작 | 동작 |
| --- | --- |
| 5 → 휠 클릭 | 블록 건, 샷건, 바주카, 권총, 저격총 중 하나를 선택합니다. |
| 좌클릭 | 발사합니다. 블록 건은 누르고 있으면 연사합니다. |
| 우클릭 유지 | 블록 건은 레드도트, 권총과 샷건은 아이언 사이트, 바주카는 왼쪽 조준경, 저격총은 고배율 스코프로 조준합니다. |
| R | 재장전합니다. 탄창이 비면 자동으로 재장전합니다. |
| 3 → 좌클릭 | 가까운 병정이나 성채 블록을 배트로 칩니다. 일반 성벽 한 구간은 여섯 번에 부서집니다. |
| L | 부두 다음에 북문 성채로 이동하고, 한 번 더 누르면 작업장으로 돌아옵니다. |

터치 화면은 이동 메뉴에서 **북문 성채**를 고릅니다. **5번**을 한 번 누르면 총을 장비하고 다시 누르면 총기 목록이 열립니다. 오른쪽 사격, 조준, 재장전 버튼을 사용합니다.

블록을 맞히면 흰색 X, 병정을 맞히면 빨간색 X가 뜹니다. 처치하면 중앙이 빈 굵은 X가 한 번 크게 표시됩니다. 조준하면 탄이 모이고 먼 거리에서는 탄종에 따라 낙차가 생깁니다. [탄도표와 충돌 설명](docs/blocks.md)을 참고하세요.

자동차와 헬기, 보트, 회전날과 날아가는 블록에도 병정이 맞습니다. 무거운 조립체가 빠르게 들이받으면 병정이 튕겨 나갑니다.

바주카는 직격한 성채 한 구간이나 일반 블록을 한 발에 부숩니다. 반경 14m 안에서는 폭발 지점에 가까울수록 충격이 큽니다. 가까이서 쏘면 본인도 날아갑니다. 손상된 블록은 테두리의 색과 굵기로 남은 내구도를 표시합니다.

## 조립체 수리와 벽면 부착

**2번 결합 공구**로 기준 부품을 좌클릭하고 이어 붙일 부품을 좌클릭하세요. 두 부품이 멀리 떨어져 있어도 두 번째 부품과 연결된 조립체가 함께 이동합니다. 마지막에 붙인 부품을 기준으로 계속 연결할 수 있습니다. 우클릭으로 선택을 해제합니다.

**1번 망치**를 들고 **T**로 끈적이를 켜면 받침 없이 벽이나 차체 옆면에 부품을 붙일 수 있습니다. 문과 창문은 작업대 아래쪽에서 골라 설치하고 **E**로 여닫습니다.

## 첫 번째 차량

1. 작업장에 입장해 빨간 차 가까이에서 E로 탑승합니다. E를 다시 눌렀다 놓으면 시동이 걸립니다.
2. WASD로 운전하고 Space로 제동합니다. 속도를 낸 뒤 Space와 A 또는 D를 함께 눌러 드리프트하고, Space를 놓아 접지력을 회복합니다. E를 길게 누르면 내립니다.
3. L을 두 번 눌러 평지의 8륜 시험차를 찾습니다. 1번 망치로 빈 곳을 가리키고 휠을 클릭해 구동 엔진을 고르고 기존 엔진 두 개 위에 한 개씩 더 결합합니다. 각 열의 아래쪽 엔진에 전선이 연결돼 있으면 네 개가 모두 작동합니다.

| 작업 | PC 조작 |
| --- | --- |
| 이동과 시점 | WASD 이동, Shift 달리기, 달리면서 C 슬라이딩, Ctrl 유지 앉기, Space 점프, 마우스 시점 |
| 망치 / 결합 공구 / 배트 / 전선 / 블록 건 | 1 / 2 / 3 / 4 / 5, 망치로 가리킨 부품은 휠 클릭으로 제거, 빈 곳에서 휠 클릭으로 목록 열기, 좌클릭 배치 또는 타격, 우클릭 수리 |
| 운반 | G 조립체 전체, X 한 개, 휠 회전, B 밑면 결합, 좌클릭 윤곽에 배치, F 내려놓기 |
| 던지기 | G 길게 눌러 힘 조절, 놓으면 투척, 우클릭 취소 |
| 전력망 | V로 전환, 양쪽 단자를 좌클릭 또는 E로 선택, 전선을 조준하고 우클릭하면 제거 |
| 저장 | F5 저장, F9 불러오기, Esc 메뉴와 도움말, Windows에서 망치를 들고 Ctrl+R 초기화 |

터치 화면에서는 가로 방향을 권장합니다. 왼쪽 스틱으로 이동하고 오른쪽 화면을 쓸어 시점을 돌립니다. 공개판은 저장할 때 JSON 파일이 내려받아집니다. 같은 탭에서 F9로 복원하거나 다시 방문하면 메뉴의 저장 파일 열기를 사용하세요. Windows판은 `game/progress.json`에 저장합니다.

## 모바일 조작

오른쪽 위의 둥근 화살표로 시험장을 고르고 옆의 네 모서리 아이콘으로 전체화면을 켜고 끕니다. 왼쪽 위 막대를 누르면 체력과 배터리 상세 정보가 나옵니다.

![해온 블럭 모바일 화면](docs/blocks-mobile.png)

1번 망치를 눌러 부품과 색상을 고른 뒤 **적용**을 누릅니다. 배치 윤곽이 표시되면 회전 버튼으로 90도씩 돌립니다. 아래에서 결합면을 바라보면 자동으로 밑면에 맞춰집니다. 2번은 결합 공구, 3번은 배트, 4번은 전선, 5번은 블록 건입니다.

![모바일 부품과 색상 선택](docs/blocks-workbench.png)

## 이동 중 작업

헬기에 발판을 붙이고 이륙한 뒤 E를 길게 눌러 조종대 위로 내립니다. WASD로 옆 발판까지 걸어가 1번 망치로 블럭을 붙이거나 수리할 수 있습니다. 주행 중인 차와 배에서도 발밑 블럭의 이동과 회전을 따라갑니다. [헬기에서 조립과 수리](examples/Blockyard/deck-work.json)와 [자동차·보트 보행](examples/Blockyard/ride-deck.json)을 CLI로 재현할 수 있습니다.

![비행 중 발판에서 새로 붙인 블럭을 수리하는 모습](docs/blocks-deck-work.png)

웹에서는 마우스로 **창의 모드**을 누르면 포인터가 잠깁니다. 휠을 클릭해 부품을 고르면 게임으로 돌아옵니다.

![웹에서 선택한 도구, 부품, 조작법과 배터리 상태 확인](docs/blocks-web-hud.png)

## 공중 하차

차와 배, 헬기에서 E를 길게 누르면 시동 상태를 유지한 채 내립니다. 비행 중에는 조종대 위 발판에 섭니다. 시동이 켜져 있고 전력과 양력이 충분하면 헬기가 하차 고도를 유지합니다. 다시 E를 누르면 같은 조종대에 탑승합니다. [공중 하차 시험](examples/Blockyard/hover.json)과 [태양광 패널 선회 시험](examples/Blockyard/solar-flight.json)을 CLI로 재현할 수 있습니다.

![해온 블럭 비행 중 조종대 위 재탑승](docs/blocks-hover.png)

## Windows에서 빌드하기

Python 3.11 이상, CMake 3.24 이상, Visual Studio C++ 빌드 도구, FXC와 DXC를 포함한 Windows SDK가 필요합니다. 빌드가 끝나면 저장소 루트에서 다음 명령으로 게임과 에이전트용 재현 시험을 실행할 수 있습니다.

```powershell
.\haeon.cmd rebuild
.\haeon.cmd init .\MyBlocks --template blockyard
.\haeon.cmd run .\MyBlocks --quality high
.\haeon.cmd simulate .\MyBlocks --ops "@.\MyBlocks\motor-stack.json"
.\haeon.cmd simulate .\MyBlocks --ops "@.\MyBlocks\tandem.json"
.\haeon.cmd simulate .\MyBlocks --ops "@.\MyBlocks\carry-guide.json"
.\haeon.cmd build .\MyBlocks --quality high --out .\Windows
.\haeon.cmd verify .\Windows
```

소스만 바꿨다면 `.\haeon.cmd rebuild`로 컴파일한 뒤 `.\haeon.cmd run .\examples\Blockyard`로 확인합니다. `build`로 내보낸 게임은 별도의 사본이므로 새로 내보내야 변경이 반영됩니다. 로컬 도구가 `.haeon/toolchain`과 `.haeon/emsdk`에 있으면 `haeon.cmd`가 빌드 시 자동으로 불러옵니다. 두 디렉터리는 Git에 포함되지 않습니다.

## 브라우저에서 빌드하기

Emscripten 환경에서 `em++`를 사용할 수 있게 설정합니다. 배포용 WebAssembly가 들어 있는 SDK를 내려받았다면 첫 줄을 생략할 수 있습니다.

```powershell
.\haeon.cmd rebuild-web
.\haeon.cmd web .\examples\Blockyard --quality medium --out .\WebBuild
.\haeon.cmd verify .\WebBuild
python -m http.server 8080 --bind 127.0.0.1 --directory WebBuild
```

브라우저에서 [로컬 게임](http://127.0.0.1:8080/)을 엽니다. WebGL 2와 WebAssembly가 필요합니다. 웹 배포 ZIP을 쓰는 경우 압축을 풀고 `index.html`이 있는 폴더를 HTTP 서버의 루트로 지정합니다.

## 로컬 멀티 생존 서버

Windows와 웹을 위 순서대로 빌드한 다음 저장소 루트에서 실행하세요. 서버는 같은 컴퓨터의 접속만 받으며 기본 정원은 8명입니다. HTML 내보내기는 처음 한 번만 실행합니다. 업데이트할 때는 새 파일명으로 내보내고 서버의 `--client`에도 같은 경로를 지정하세요.

```powershell
python -m pip install "aiohttp>=3.13,<4"
.\haeon.cmd html .\examples\Blockyard --quality medium --out .\WebBuild\game.html
python -X utf8 -B .\cli\survival.py --local --game .\Windows\game --client .\WebBuild\game.html --store .\worlds\survival.json
```

[브라우저로 접속](http://127.0.0.1:8731/#multiplayer)하거나 PC판 시작 화면에서 **3**을 누르세요. 두 명이 함께 시험할 때는 브라우저 탭마다 다른 이름을 쓰세요. 서버를 종료할 때는 **Ctrl+C**를 한 번 누르고 저장이 끝날 때까지 기다리세요. [동승, 전투, 상점과 거래 안내](docs/survival-room.md)

## 소스와 검사

- [조립, 전력망, 하중, 충돌과 주행](src/blocks.hpp)
- [총기와 병정, 성벽 피해 계산](src/block_combat.inl)과 [성채와 무기 그리기](src/block_combat_draw.inl)
- [3D 조립체와 보행 애니메이션](src/block_draw.inl)
- [Windows 화면](src/block_hud.inl)과 [웹 조작 및 계기판](web/blocks.js)
- [블록 프로젝트와 재현 시나리오](examples/Blockyard/)
- [C++ 물리 및 게임 테스트](tests/block_tests.cpp)와 [CLI 통합 테스트](tests/test_engine.py)

```powershell
python -B tests/test_engine.py Engine.test_block_castle Engine.test_block_decks Engine.test_block_stacks Engine.test_block_tools Engine.test_block_brand Engine.test_blockyard Engine.test_block_events Engine.test_block_bank Engine.test_block_battery Engine.test_block_field
```

블록, 결합, 전선 수에 고정 상한이 없습니다. 전선은 길이에 따라 끊어지지 않습니다. 대형 작업장에서는 기기 메모리와 성능에 따라 저장 시간과 프레임 속도가 달라집니다. 차체의 기울기와 로터 양력, 부력은 게임용 근사 모델입니다. 배포에 사용한 계정 정보나 개인 저장 파일은 포함하지 않습니다.
