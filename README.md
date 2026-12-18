# 해온 블럭

[웹에서 바로 플레이](https://aiedue.ddns.net/haeon-block/) · [Windows 게임과 개발 키트](https://github.com/y5496694/haeon-block/releases/latest) · [조작법과 물리 규칙](docs/blocks.md) · [AI 에이전트 스킬](.agents/skills/haeon-blocks/SKILL.md)

해온 블럭은 블록을 조립하고 전선을 연결해 자동차, 헬기, 모터보트를 만드는 3D 물리 샌드박스입니다. [해온 네이티브](https://github.com/y5496694/haeon-native) 기반의 C++ 시뮬레이션을 Windows와 WebAssembly에서 함께 실행합니다.

![해온 블럭에서 조립체를 들고 배치 위치를 맞추는 장면](docs/blocks-hand.png)

## 첫 번째 차량

1. 작업장에 입장해 빨간 차 가까이에서 E로 탑승합니다. E를 다시 눌렀다 놓으면 시동이 걸립니다.
2. WASD로 운전하고 Space로 제동합니다. E를 길게 누르면 내립니다.
3. M을 두 번 눌러 평지의 8륜 시험차를 찾습니다. 1번 망치로 휠을 클릭해 구동 엔진을 고르고 기존 엔진 두 개 위에 한 개씩 더 결합합니다. 각 열의 아래쪽 엔진에 전선이 연결돼 있으면 네 개가 모두 작동합니다.

| 작업 | PC 조작 |
| --- | --- |
| 이동과 시점 | WASD, Shift 달리기, Space 점프, 마우스 시점 |
| 망치 / 야구 배트 / 전선 | 1 / 2 / 3, 휠 클릭 부품 선택, 좌클릭 배치 또는 타격, 우클릭 수리 |
| 운반 | G 조립체 전체, X 한 개, 휠 회전, B 밑면 결합, 좌클릭 윤곽에 배치, F 내려놓기 |
| 던지기 | G 길게 눌러 힘 조절, 놓으면 투척, 우클릭 취소 |
| 전력망 | V로 전환, 양쪽 단자를 좌클릭 또는 E로 선택, 전선을 조준하고 우클릭하면 제거 |
| 저장 | F5 저장, F9 불러오기, Esc 메뉴와 도움말 |

터치 화면에서는 가로 방향을 권장합니다. 왼쪽 스틱으로 이동하고 오른쪽 화면을 쓸어 시점을 돌립니다. 공개판은 저장할 때 JSON 파일이 내려받아집니다. 같은 탭에서 F9로 복원하거나 다시 방문하면 메뉴의 저장 파일 열기를 사용하세요. Windows판은 `game/progress.json`에 저장합니다.

## 모바일 조작

오른쪽 위의 둥근 화살표로 시험장을 고르고 옆의 네 모서리 아이콘으로 전체화면을 켜고 끕니다. 왼쪽 위 막대를 누르면 체력과 배터리 상세 정보가 나옵니다.

![해온 블럭 모바일 화면](docs/blocks-mobile.png)

1번 망치를 눌러 부품과 색상을 고른 뒤 **적용**을 누릅니다. 배치 윤곽이 표시되면 회전 버튼으로 90도씩 돌립니다. 아래에서 결합면을 바라보면 자동으로 밑면에 맞춰집니다. 2번은 야구 배트, 3번은 전선입니다.

![모바일 부품과 색상 선택](docs/blocks-workbench.png)

## 이동 중 작업

헬기에 발판을 붙이고 이륙한 뒤 E를 길게 눌러 조종대 위로 내립니다. WASD로 옆 발판까지 걸어가 1번 망치로 블럭을 붙이거나 수리할 수 있습니다. 주행 중인 차와 배에서도 발밑 블럭의 이동과 회전을 따라갑니다. [헬기에서 조립과 수리](examples/Blockyard/deck-work.json)와 [자동차·보트 보행](examples/Blockyard/ride-deck.json)을 CLI로 재현할 수 있습니다.

![비행 중 발판에서 새로 붙인 블럭을 수리하는 모습](docs/blocks-deck-work.png)

웹에서는 마우스로 **작업장 입장**을 누르면 포인터가 잠깁니다. 휠을 클릭해 부품을 고르면 게임으로 돌아옵니다.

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

## 브라우저에서 빌드하기

Emscripten 환경에서 `em++`를 사용할 수 있게 설정합니다. 배포용 WebAssembly가 들어 있는 SDK를 내려받았다면 첫 줄을 생략할 수 있습니다.

```powershell
.\haeon.cmd rebuild-web
.\haeon.cmd web .\examples\Blockyard --quality medium --out .\WebBuild
.\haeon.cmd verify .\WebBuild
python -m http.server 8080 --bind 127.0.0.1 --directory WebBuild
```

브라우저에서 [로컬 게임](http://127.0.0.1:8080/)을 엽니다. WebGL 2와 WebAssembly가 필요합니다. 웹 배포 ZIP을 쓰는 경우 압축을 풀고 `index.html`이 있는 폴더를 HTTP 서버의 루트로 지정합니다.

## 소스와 검사

- [조립, 전력망, 하중, 충돌과 주행](src/blocks.hpp)
- [3D 조립체와 보행 애니메이션](src/block_draw.inl)
- [Windows 화면](src/block_hud.inl)과 [웹 조작 및 계기판](web/blocks.js)
- [블록 프로젝트와 재현 시나리오](examples/Blockyard/)
- [C++ 물리 및 게임 테스트](tests/block_tests.cpp)와 [CLI 통합 테스트](tests/test_engine.py)

```powershell
python -B tests/test_engine.py Engine.test_block_decks Engine.test_block_stacks Engine.test_block_tools Engine.test_block_brand Engine.test_blockyard Engine.test_block_events Engine.test_block_bank Engine.test_block_battery Engine.test_block_field
```

현재 싱글 플레이용입니다. 활성 블록은 최대 256개, 전선은 최대 2,048개입니다. 차체의 기울기와 로터 양력, 부력은 게임용 근사 모델입니다. 배포에 사용한 계정 정보나 개인 저장 파일은 포함하지 않습니다.
