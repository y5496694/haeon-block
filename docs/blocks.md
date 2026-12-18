# 해온 블럭

블럭을 조립하고 전선을 연결해 자동차, 헬기, 배를 만드는 3D 게임이다. [예제 프로젝트](../examples/Blockyard/project.json)와 [재생 명령](../examples/Blockyard/demo.json)은 같은 C++ 월드와 렌더러를 사용한다.

![해온 블럭 작업장과 빨간 시험 차량](blocks.png)

## 바로 플레이하기

[웹에서 플레이](https://aiedue.ddns.net/haeon-block/) · [GitHub 소스](https://github.com/y5496694/haeon-block)

브라우저에서는 WebGL 2와 WebAssembly를 사용한다. PC는 작업장 입장 후 마우스로 시점을 돌리고, 터치 기기는 가로 화면에서 왼쪽 스틱으로 이동하고 오른쪽 화면을 쓸어 시점을 돌린다. 우측 상단 메뉴에서 저장하거나 불러온다. 공개 웹 게임은 저장하면 JSON 파일을 내려받는다. 같은 탭에서는 F9로 복원하고 새로 접속한 경우에는 메뉴에서 저장 파일 열기를 선택한다. 일반 로컬 서버에서는 브라우저 저장소를 사용한다.

마우스로 **작업장 입장**을 클릭하면 포인터가 잠긴다. 휠을 클릭하면 부품 목록을 열고, Esc나 P로 메뉴를 연다. 부품을 선택하거나 게임으로 돌아오면 잠금을 다시 요청한다. 브라우저가 요청을 보류하면 **클릭해서 마우스 잠금**을 누른다. 하단에서 1은 망치, 2는 야구 배트, 3은 전선이다. 망치 위의 작은 그림은 다음에 배치할 부품이다.

![웹판의 도구칸과 조립 안내](blocks-web-hud.png)

Windows x64 실행본은 압축을 풀고 `game` 폴더 옆의 `해온 블럭.exe`를 실행한다. 작업표시줄과 창에 같은 조립 블럭 아이콘이 표시된다. F5 저장 파일은 실행본의 `game/progress.json`에 기록된다. 쓰기 가능한 폴더에서 실행한다.

직전 다중 배터리 버전에서 이어 하려면 새 폴더에 압축을 풀고 기존 `game/progress.json`을 새 게임의 같은 위치에 복사한 뒤 F9를 누른다. 필드나 부품 배치가 다른 버전의 저장 파일은 호환되지 않는다.

기본 프로젝트의 [Windows 아이콘](../src/windows/blocks.ico)은 실행 파일에 포함된다. 아이콘을 바꿀 때는 [벡터 그리기 스크립트](../src/windows/draw-blocks.ps1)를 수정해 실행한 뒤 게임을 다시 빌드한다.

## 휴대폰과 태블릿에서 조작하기

![모바일 아이콘과 세 칸의 도구 모음](blocks-mobile.png)

오른쪽 위에는 왼쪽부터 **시험장 이동**, **전체화면**, **메뉴**가 있다. 둥근 화살표를 누르고 목적지를 고르면 현재 조립 상태를 유지한 채 이동한다. 운전 중이면 먼저 내리고 물건을 들고 있으면 내려놓는다. 전체화면은 브라우저가 지원하면 같은 버튼으로 켜고 끈다. 왼쪽 위 체력·배터리 막대를 누르면 상세 정보가 나온다.

1. **망치**를 눌러 부품과 색상을 고르고 **적용**을 누른다. 조준선에 배치 윤곽이 뜨면 회전 아이콘으로 90도씩 돌린다. 아래에서 결합면을 올려다보면 자동으로 밑면에 맞춰진다.
2. 오른쪽 **노란 큐브**로 배치하고 **렌치**로 수리한다. 청록색 점프 버튼으로 뛰고, 손바닥을 눌러 조립체를 든다. 한 부품만 떼려면 망치에서 **분해 도구**를 고른다.
3. **전선**을 눌러 두 단자를 차례로 연결한다. 전선을 조준하고 가위 버튼을 누르면 제거된다. 운전대 아이콘으로 탑승한 뒤 전원 버튼을 짧게 누르면 시동이 바뀌고, 길게 누르면 내린다.

![망치에서 부품과 색상 고르기](blocks-workbench.png)

## 시험장 둘러보기

**맨손이나 도구를 든 채 M**을 누르면 경사로 → 평지 → 화물 헬기장 → 쌍동선 부두 → 원래 작업장 순으로 이동한다. 이동해도 만든 부품과 전력량은 유지된다. 이동 지점에 블록이 있으면 먼저 치운다. 운전 중에는 E를 길게 눌러 내린다.

1. **빨간 차** — 시작 위치에서 E로 탑승하고 다시 E로 시동을 건다. W로 출발하고 Space로 제동한다. 앞의 3단 벽은 충돌 시험용이다. 충돌한 면이 가장 큰 피해를 입고 반대쪽으로 갈수록 충격이 줄어든다. 시동이 꺼진 차는 뒤쪽에 서서 Ctrl과 WASD로 천천히 밀고 방향을 바꾼다.
2. **8륜차** — M을 한 번 누르면 경사로, 한 번 더 누르면 평지에 도착한다. 두 차 모두 차체 두 개를 긴 상판 두 장으로 연결했다. 경사로 차에는 파란색 오른쪽 구동 엔진의 전선만 빠져 있다. V를 누르고 파란 엔진에 E, 오른쪽 차대에 E를 누른 다음 V로 끝낸다. 탑승해 모터 수가 2로 바뀌는지 확인한다. 검은 추를 중앙 배터리 양옆에 하나씩 붙이면 총질량이 65에서 107로 증가한다.
3. **화물 헬기** — M으로 헬기장에 이동해 탑승·시동하고 Space를 누른다. 양쪽 로터 모터의 위에 프로펠러를 돌기 4개로 각각 결합한다. 제어석·배터리·각 모터를 같은 전선망에 연결한다. 모터 하나의 전선을 빼면 질량 70을 들 수 없다. 두 세트의 최대 지지 질량은 96이다. 공중에서 E를 길게 누르면 조종대 위로 내린다.
4. **쌍동선** — M으로 부두에 이동한다. 선체마다 후방 모터가 하나씩 달려 있다. 긴 상판으로 선체 둘을 잇고 제어석과 배터리, 각 선체를 배선하면 두 모터를 함께 쓴다. 구동 엔진을 추가로 장착·배선하면 추진력과 소비 전력이 더 늘어난다. 짐을 더 실어 흘수와 속도를 비교한다.
5. **충전대** — 원래 작업장 우측의 흰 발전기를 조준하고 E로 급유한다. 태양광 패널은 일조량 100%에서 초당 최대 0.65, 연료 발전기는 초당 최대 8.00을 공급한다. 두 종류를 한 대씩 더 연결하면 초당 최대 17.30이다. 전체가 가득 차고 소비가 없으면 연료 사용이 멈춘다.
6. **하중과 수리** — 작업장 왼쪽 노란 상판에 검은 추를 얹는다. 붉은 파장이 보이면 망치로 수리하고 추를 들어 과부하를 해소한다. 무너진 지지대는 새로 설치한다.

## 조작

| 작업 | 조작 |
|---|---|
| 이동·시점 | WASD, 마우스 이동, Shift 달리기, Space 점프 |
| 도구·부품 | 1 망치, 2 야구 배트, 3 전선. 망치는 좌클릭으로 선택한 부품을 배치하고 우클릭으로 수리한다. 배트는 좌클릭으로 휘두른다. V는 전선 모드를 켜고 끈다. |
| 부품 작업대 | 망치를 들고 휠을 클릭해 부품 18종, 분해 또는 전선 도구를 고른다. 망치 위의 작은 아이콘이 선택한 부품이다. 휠로 회전하고 C로 색상을 바꾼다. 분해 도구는 좌클릭으로 한 부품만 분리한다. |
| 운반 | G로 조립체 전체, X로 한 개만 든다. 손에 든 채로 배치될 전체 윤곽과 결합 핀 수가 보인다. 휠로 90° 회전하고 B로 밑면을 선택한다. 좌클릭하면 표시한 위치에 결합한다. 빨간 윤곽은 배치할 수 없는 곳이다. F는 발앞에 결합 없이 내려놓는다. |
| 배치·결합 | 운반 중 1 또는 H로 색상 편집 모드를 연다. 휠 또는 Z로 90° 회전, 1~7 또는 C로 색상 변경, 좌클릭 또는 F로 확정한다. 아래에서 윗블록 밑면을 겨냥하거나 B로 아래 결합을 켠다. |
| 취소 | 색상 편집 모드에서 우클릭하면 배치를 취소하고 조립체를 계속 든다. H로 미리보기와 운반을 전환할 수 있다. |
| 투척 | 든 상태에서 G를 길게 눌러 힘과 궤적·예상 충돌점을 확인하고 놓으면 던진다. 약 1.2초에 최대 힘에 도달한다. 누른 채 우클릭하면 물건을 계속 든다. |
| 배선·삭제 | V로 전선 모드를 켜고 끈다. 부품이나 단자 두 곳을 좌클릭 또는 E로 선택해 연결한다. 기존 전선은 강조된 선을 조준하고 우클릭 또는 Delete로 제거한다. 빈 곳에 우클릭하면 시작 단자 선택만 취소한다. |
| 배터리·발전 | I로 추적 고정·해제, Y로 일조량 0%·100% 전환. 발전기를 조준하고 E로 주변 연료통이나 손에 든 연료통을 투입한다. |
| 탑승·운전 | E 탑승, 탑승 후 E 짧게 시동 켜기·끄기, E 길게 하차. W·S 전후진, A·D 방향 전환, 차는 Space 제동, 헬기는 Space 상승·Shift 하강 |
| 메뉴 | Esc → 도움말·저장·불러오기·종료. F1 화면 표시, F5 저장, F9 불러오기, R 초기화 |

## 모터 적층과 차대 연결

구동 엔진끼리 수직으로 끼우면 결합부로 전력이 전달된다. 두 열에 두 층씩 쌓고 각 열의 아래 엔진 한 개씩만 전력망에 연결하면 네 개 모두 구동한다. 한 열의 전원을 끊으면 두 개만 남는다. 전선을 추가해도 출력은 중복되지 않는다. 로터 모터도 네 핀을 맞춰 쌓을 수 있다. 같은 축의 모터가 늘면 회전이 빨리 붙고 전력 소비가 늘지만 최대 양력은 프로펠러 수로 결정된다.

차대 앞뒤를 같은 높이와 방향으로 맞추고 끝면을 조준해 배치하면 네 핀으로 맞물린다. 차대에는 각각 전선을 연결한다. 긴 차량의 조향은 앞뒤 바퀴 간격에 따라 느려지고, 저속 접촉 시 연결부가 충격을 일부 흡수한다. 고속으로 충돌하면 손상되거나 분리될 수 있다.

[엔진 네 개](blocks-motor-stack.png) · [앞뒤 차대 연결](blocks-tandem.png) · [발을 내딛는 방향](blocks-walk.png)

[모터 적층 시험](../examples/Blockyard/motor-stack.json)과 [앞뒤 차대 주행](../examples/Blockyard/tandem.json)은 각각 `motors`, `installedMotors`, `chassisCouplers`를 보고 판정한다. [운반 시험](../examples/Blockyard/carry-guide.json)은 `blocks.heldPose`와 `blocks.placementPreview`에 손 위치와 배치 예정 좌표를 따로 내보낸다. `state.placementValid`와 `state.placementPins`로 실제 배치 여부와 결합 수를 확인한다.

## 시동 유지와 공중 하차

E를 짧게 눌렀다 놓으면 시동이 전환된다. E를 길게 눌러 내릴 때 시동 상태는 유지된다. 차와 배는 운전 입력을 받지 않으므로 남은 속도로 움직이다 감속한다. 켜진 엔진은 대기 중에도 전력을 사용한다.

헬기가 공중에 있을 때 내리면 조종대 위에 발판이 펼쳐진다. 이전에 누르던 이동키와 상승키는 놓았다 다시 눌러야 적용된다. E로 재탑승하거나 직접 걸어 나갈 수 있다. 위 공간이 막혔으면 하차하지 않는다. 시동이 켜져 있고 양력이 충분하면 하차한 높이를 유지한다. 배터리가 방전되거나 로터가 분리되면 추락할 수 있다.

[공중 하차 예제](../examples/Blockyard/hover.json)는 `use: true`와 `holdE: true`로 E를 길게 누르고 4초간 유지한 다음 다시 탑승한다. `standingSeat`가 서 있는 조종대 ID이고 `hoverHeight`는 고도 제어의 목표인 조종대 바닥의 월드 Y 좌표다.

![조종대 위 공중 하차](blocks-hover.png)

## 이동 중에 조립하고 수리하기

조종대 옆에 발판을 연결해 두면 공중에서 하차한 뒤 WASD로 발판을 걸어 다닐 수 있다. 움직이는 차나 배에서도 발밑 블럭의 이동과 회전을 따라간다. 연결된 블럭 사이에서 높이 차가 0.91m 이하면 머리 위 공간을 확인한 뒤 자동으로 올라간다. 더 높은 턱은 Space로 점프한다. 점프하거나 가장자리에서 벗어나면 직전 발판의 속도가 남고 발판을 계속 따라가지는 않는다.

1번 망치를 들고 휠 클릭으로 부품을 선택한다. 결합할 면을 조준한 뒤 좌클릭하면 새 블럭이 함께 움직인다. 손상된 블럭은 조준하고 우클릭해 수리한다. 비행 중 추가 하중이 양력을 초과하면 헬기가 내려갈 수 있다.

![공중에서 옆 발판으로 옮겨 조립하는 모습](blocks-deck-work.png)

[헬기 조립·수리 예제](../examples/Blockyard/deck-work.json)와 [자동차·보트 보행 예제](../examples/Blockyard/ride-deck.json)는 `state.standingBlock`으로 발밑 블럭을 확인한다. 발이 떨어져 있거나 운전 중이면 이 값은 빈 문자열이다.

## 헬기 부착물의 회전

[태양광 헬기 시험](../examples/Blockyard/solar-flight.json)은 양쪽에 태양광 패널을 90도씩 반대 방향으로 달고 배터리에 배선한 뒤 좌우로 선회한다. 부품 고유의 장착 각도는 유지된다. 동체와 패널, 전선 단자가 같은 축을 중심으로 기울어야 한다. 스냅샷의 `frameYaw`는 공통 기준 방향이고 `yaw`는 개별 부품의 월드 방향이다. 프로펠러 자체 회전은 별도다.

![태양광 패널 두 개를 장착한 헬기의 선회](blocks-solar-flight.png)

## 망치와 전선

[V 전선 모드](blocks-wire-idle.png)에서 시작·다음 단자와 제거 안내가 배경 없이 화면 위에 표시된다.

[망치로 가로보 배치](blocks-tools.png) · [손에 든 부품 배치](blocks-hand.png) · [단자 선택](blocks-wire.png) · [전선 제거](blocks-cut.png)

[망치 예제](../examples/Blockyard/hammer.json)에서 `hammerPart`, `hammerPaint`, `hammerValid`, `hammerPins`를 확인한다. 부품을 고르거나 미리 볼 때는 부품 수가 늘지 않는다. 좌클릭할 때 부품 한 개가 추가된다.

[전선 예제](../examples/Blockyard/wiring.json)는 경사로 차량의 차대와 모터를 연결하고 제거한 뒤 다시 연결한다. `wirePort`는 연결할 부품, `source`는 첫 단자, `wireAim`은 우클릭으로 제거할 선이다. 이미 연결된 단자를 다시 선택해도 전선은 유지된다.

## 배터리 계기판

배터리 하나의 용량은 100이다. 같은 전선망에 연결된 배터리 세 개의 전체 용량은 300이다. 전선을 고리처럼 연결해도 같은 부품은 한 번만 센다. 이미 사용한 배터리를 추가하면 그 배터리의 남은 에너지만 더해진다. 배터리끼리 연결하는 순간에 잔량을 서로 옮기지 않는다.

- 작업장에서 M을 두 번 눌러 평지 시험장으로 간다. 망치로 긴 상판의 중앙 배터리 양옆에 배터리를 하나씩 추가한 뒤, V를 눌러 전선 도구를 연다. 기존 배터리에 E, 추가한 배터리에 E를 누른다. 다른 하나도 연결하고 V로 마친다. E로 탑승하고 다시 E로 시동을 걸면 세 배터리가 함께 소모된다.
- 계기판 상단은 전체 충전율, 현재 에너지 / 총용량, 전체 충전율의 초당 변화를 표시한다. 아래 목록은 개별 ID, 잔량 막대, 충전율과 초당 변화량을 표시한다. 5개부터는 보행·운전 중 N으로 다음 네 개를 본다. I로 보행 중 추적을 고정하거나 해제한다.
- 충전할 때는 여유가 있는 배터리끼리, 소비할 때는 에너지가 남은 배터리끼리 균등하게 분담한다. 완충 또는 방전되는 순간 남은 몫을 다른 배터리가 나눠 맡는다. 발전량과 소비량의 단위는 에너지/초이며 %/s는 초당 충전율 변화(%p)다.
- 배터리를 조준하면 그 배터리의 잔량과 부품 내구도가 따로 보인다. 직접 들면 자동으로 추적하고, 조립체 내부 전선은 유지하되 외부 연결은 뺀다. 이동·보관 중에는 기존 잔량을 보존한다. 빠진 선을 다시 배선하면 그때의 잔량으로 합산한다.
- 탈것의 제어석과 구동 부품에는 최소 한 개의 배터리를 함께 장착하고 배선한다. 연결된 예비 배터리가 있으면 주 배터리가 비어도 시동을 유지한다. 장착한 배터리가 없으면 ‘배터리 없음 --’, 전선이 빠지면 ‘전선 미연결’, 모두 비면 ‘배터리 방전’이다.
- 태양광을 먼저 사용하고 추가로 필요한 만큼 연료 발전기를 쓴다. 모두 완충된 뒤에도 시동을 켜 두면 구동에 필요한 전력을 공급한다. 소비가 없고 모두 가득 차면 연료를 쓰지 않는다.

![세 배터리가 동시에 충전되는 계기판](blocks-battery-bank.png)

[주행 중 개별 소비량](blocks-battery-drive.png) · [6개 연결 후 두 번째 페이지](blocks-battery-pages.png) · [단일 배터리](blocks-meter.png)

[배터리를 옮긴 뒤](blocks-relocate.png) · [배터리를 제거한 차](blocks-nopack.png) · [추가 발전기와 패널](blocks-grid.png) · [부품 작업대](blocks-workbench.png)

## 새 프로젝트와 CLI

저장소 루트에서 PowerShell로 실행한다. 소스만 받은 경우 먼저 `.\haeon.cmd rebuild`로 Windows 플레이어를 만든다. 새 프로젝트와 빌드에는 비어 있는 새 경로를 사용한다.

```powershell
.\haeon.cmd init .\Yard --template blockyard --title "내 조립 작업장"
.\haeon.cmd validate .\Yard
.\haeon.cmd run .\Yard --quality high
.\haeon.cmd simulate .\Yard --ops "@.\Yard\circuit.json" --save .\car.json
.\haeon.cmd run .\Yard --load .\car.json
.\haeon.cmd capture .\Yard --ops "@.\Yard\overload.json" --out .\risk.png
.\haeon.cmd record .\Yard --ops "@.\Yard\demo.json" --fps 30 --timeout 480 --out .\frames
.\haeon.cmd build .\Yard --quality high --out .\Yard-Windows
.\haeon.cmd verify .\Yard-Windows
```

`schema project`와 `schema ops`로 JSON 형식을 조회할 수 있다. `simulate`는 매번 초기 상태에서 시작한다. 이어서 조작하려면 `--save`로 저장한 파일을 다음 호출의 `--load`에 지정한다. 실행 중인 월드를 제어하려면 `live`와 `send`를 쓴다.

```powershell
$session = (.\haeon.cmd live .\Yard --headless | ConvertFrom-Json).session
try {
    $result = .\haeon.cmd send .\Yard $session --ops "@.\Yard\overload.json" | ConvertFrom-Json
    $result.snapshot.blocks.parts | Where-Object id -eq "postA" | Select-Object load,hp
    '[{"op":"block","cmd":"repair","id":"postA"},{"op":"step","frames":1}]' |
        .\haeon.cmd send .\Yard $session --ops - --save .\fixed.json
} finally {
    '[{"op":"quit"}]' | .\haeon.cmd send .\Yard $session --ops -
}
```

### 결합 좌표와 예제

좌표는 [X, Y, Z] 순서이고, Y가 위쪽이다. `at`은 부품 바닥면 중심이다. 돌기 간격은 한 칸이다. 돌기와 구멍 번호는 각 부품의 로컬 좌표에서 X와 Z가 모두 가장 작은 칸부터 0으로 시작한다. X 방향으로 먼저 증가하고 다음 Z 행으로 넘어간다. 전체 번호는 `z * 폭 + x`다. 서로 90° 배수로 정렬된 윗면 돌기와 아랫면 구멍이 맞물린다. 다른 부품과 겹치면 배치를 거부한다.

아래 명령을 새 JSON 파일로 저장해 `--ops`에 전달하면 같은 바닥판에 첫 블록은 2개, 두 번째 블록은 4개의 돌기로 붙는다. 첫 블록을 다시 들면 세 부품이 함께 들린다.

```json
[
  {"op":"block","cmd":"spawn","id":"base","kind":"plate","at":[28,0,0]},
  {"op":"block","cmd":"spawn","id":"first","kind":"brick","at":[31,0,5]},
  {"op":"block","cmd":"spawn","id":"second","kind":"brick","at":[35,0,7]},
  {"op":"block","cmd":"grab","id":"first"},
  {"op":"block","cmd":"attach","id":"base","stud":0,"socket":1},
  {"op":"block","cmd":"grab","id":"second"},
  {"op":"block","cmd":"attach","id":"base","stud":2,"socket":0},
  {"op":"block","cmd":"grab","id":"first"},
  {"op":"block","cmd":"place","at":[32,0.42,0],"yaw":90},
  {"op":"step","frames":15}
]
```

| `block` 명령 | 인자와 동작 |
|---|---|
| `spawn`, `select` | 생성에는 id, kind, at이 필요하다. yaw, paint, charge, fuel, velocity, snap을 지정할 수 있다. select는 kind로 제작할 부품을 고른다. |
| `grab`, `place` | id로 전체를 들거나 single을 true로 설정해 하나만 든다. 지정한 at은 쥔 부품 기준이다. yaw는 도 단위다. snap을 false로 두고 velocity로 던질 수 있다. |
| `attach`, `bond`, `detach` | attach는 고정된 아래 부품 id와 stud에 손에 든 부품의 socket을 맞춘다. quarter는 상대 90° 회전 횟수다. bond는 이미 정렬된 id와 to를 잇는다. detach는 id에 닿은 결합만 푼다. |
| `wire`, `unwire` | id와 to 단자 사이에 전선을 연결하거나 제거한다. |
| `switch`, `enter`, `exit` | 제어석 id와 on으로 시동을 설정한다. 제어석에서 9m 이내라면 enter에 id를 주어 탑승한다. exit로 내린다. |
| `fuel`, `sun` | 발전기 id와 연료통 to로 급유한다. sun의 sunlight는 0~1이다. |
| `impact`, `repair` | id에 velocity로 속도 변화를 주고 충격 손상을 계산한다. repair는 해당 부품과 연결된 결합의 내구도를 회복한다. |
| `paint`, `scrap` | id에 paint 0~6 색상을 적용하거나 해당 부품을 제거한다. |
| `slot`, `recipe`, `disassemble` | slot은 1(망치), 2(배트), 3(전선)이다. select는 망치에 기억할 부품을 고른다. recipe는 kind의 망치 미리보기를 열고 disassemble은 한 부품을 분해하는 도구를 고른다. |
| `build`, `cancel`, `bat` | 운반 중 on으로 배치를 전환한다. cancel은 투척 또는 배치를 취소한다. bat은 가까운 id를 타격한다. |
| `aim`, `throw` | aim에 on을 true로 주고 power 0~1로 궤적을 조회한다. throw는 주어진 power로 발사한다. |
| `monitor` | id에 배터리 이름과 on을 true로 준다. on을 false로 주면 추적을 해제한다. |

아래 결합은 `attach`에 `"below":true`를 더한다. 이때 id는 위쪽 고정 부품, socket은 고정 부품의 구멍, stud는 들고 있는 아래쪽 부품의 돌기다. [밑면 예제](../examples/Blockyard/under.json)로 확인한다.

`step`의 frames는 60Hz 기준이다. move는 [좌우, 전후], look은 [상하 각도, 좌우 각도]다. 버튼은 한 번만 누르고 move, jump, sprint, push, holdG 값은 지정한 프레임 동안 유지한다. 보행 중 push는 Ctrl, 탑승 중 jump는 제동 또는 상승, sprint는 헬기 하강이다. buttons에 M, E, Exit, I, G, F, X, H, B, V, Y, C, MMB, WheelUp, WheelDown, LMB, RMB 등을 넣는다.

```json
[
  {"op":"warp","at":[-32,0,10],"look":[-24,0]},
  {"op":"block","cmd":"select","kind":"brick"},
  {"op":"step","buttons":["LMB"],"frames":2},
  {"op":"step","buttons":["X"],"frames":2},
  {"op":"step","buttons":["G"],"holdG":true,"frames":60},
  {"op":"step","buttons":["RMB"],"frames":1}
]
```

마지막 단계에 RMB를 빼고 holdG를 생략하면 던진다. [투척 예제](../examples/Blockyard/throw.json)에서 발사 전 `snapshot.blocks.trajectory`와 landing을 읽을 수 있다. `snapshot.blocks.parts`는 질량, 내구도, supportedMass, contacts, charge, solarIn, fuelIn, drain, ratedOutput, output 등을 제공한다. links의 sockets 배열은 결합 번호 쌍이다. wires는 단자와 거리를 담는다.

### 배터리별 잔량 확인하기

```powershell
$r = .\haeon.cmd simulate .\Yard --ops "@.\Yard\battery-bank.json" | ConvertFrom-Json
$s = $r.snapshot.state
$s | Select-Object batteryCount,totalCharge,totalCapacity,chargePercent,chargeRate,drainRate,netRate,netPercentRate
$s.batteries | Format-Table id,charge,capacity,chargeRate,drainRate,netRate,mounted
```

`batteryId`와 `charge`는 추적 중인 개별 배터리를 가리킨다. 전체는 `totalCharge`와 `totalCapacity`로, 충전율은 `chargePercent`로 읽는다. `netRate`는 초당 에너지 순증감이고 `netPercentRate`는 초당 전체 충전율 변화(%p)다. `batteries`에는 모든 페이지가 들어 있다. 개별 항목의 `mounted`는 해당 계기판의 제어석과 기계적으로 결합된 상태다. 화면의 페이지는 `batteryPage`, `batteryPages`로 확인하고 `{"op":"step","buttons":["N"],"frames":1}`로 넘긴다.

- [동시 충전](../examples/Blockyard/battery-bank.json)에서는 13, 40, 70으로 시작해 3초간 25.95를 충전한다. 전체 148.95/300, 충전율 49.65%가 된다.
- [8륜차 분산 소비](../examples/Blockyard/battery-drive.json)에서는 장착한 배터리 세 개가 구동 에너지를 나눠 낸다.
- [배터리 6개](../examples/Blockyard/battery-pages.json)에서는 완충된 한 개를 제외한 다섯 개가 충전되며 두 번째 페이지를 연다.

### 같은 무게에서 구동 엔진 비교하기

```powershell
foreach ($name in 'single','flat','loaded','hill','hill-twin','downhill') {
    $r = .\haeon.cmd simulate .\Yard --ops "@.\Yard\$name.json" | ConvertFrom-Json
    $r.snapshot.state | Select-Object driver,vehicleMass,motors,groundedWheels,speed,topSpeed,roadGrade,brakePressure,drainRate
}
```

speed와 topSpeed는 m/s다. roadGrade는 경사, brakePressure는 제동력의 적용 비율이다. 0.2의 경사는 20%다. single과 flat은 같은 8륜차로 2초 동안 가속한다. loaded는 추 2개를 더 붙인다. hill과 hill-twin은 같은 경사에서 각각 1개와 2개의 엔진을 사용한다. 두 차량이 모두 오르막 구간에 있도록 종료 프레임을 각각 165와 125로 정했다.

## 물리와 전력 설정

![두 기둥과 연결된 상판의 과부하 경고](blocks-load.png)

프로젝트의 `blocks.parts`에 부품을 배치하고 `blocks.wires`에 `{"a":"helm","b":"pack"}` 형태로 전선 양끝을 설정한다. 블록 ID는 일반 엔티티 ID와 별도로 관리한다. `blocks.extent`는 원점에서 X·Z 방향으로 이동할 수 있는 부품 중심 한계다. 이 예제의 한계는 ±160m다. 전체 시험장은 320×320m이며 수조는 78×124m다. `testHill`의 [72, 9, 0]은 중심 X, 높이, 중심 Z다. 양쪽 45m 경사면과 10m 평탄부에 같은 지형 높이 함수를 적용한다.

| 종류 | 가로 × 깊이 × 높이 | 질량 | 지지 한도 |
|---|---|---:|---:|
| pin · 단위 블록 | 1 × 1 × 0.75 | 1 | 14 |
| brick · 정사각 블록 | 2 × 2 × 0.75 | 3 | 40 |
| beam · 가로보 | 4 × 1 × 0.75 | 3 | 32 |
| plate · 바닥판 | 4 × 2 × 0.42 | 4 | 48 |
| deck · 긴 상판 | 6 × 2 × 0.60 | 6 | 68 |
| post · 지지 기둥 | 1 × 1 × 2.25 | 2 | 11 |
| weight · 하중 추 | 2 × 2 × 1.45 | 21 | 120 |
| wheels · 4륜 차대 | 4 × 6 × 1.50 | 16 | 180 |
| engine · 구동 엔진 | 2 × 2 × 1.35 | 6 | 48 |
| battery · 배터리 | 2 × 2 × 1.20 | 5 | 48 |
| control · 운전 제어석 | 2 × 2 × 1.65 | 4 | 40 |
| generator · 연료 발전기 | 2 × 2 × 1.70 | 8 | 56 |
| solar · 태양광 패널 | 4 × 2 × 0.86 | 4 | 26 |
| fuel · 연료통 | 1 × 1 × 1.22 | 2 | 10 |
| skids · 헬기 동체 | 4 × 6 × 1.15 | 10 | 150 |
| motor · 로터 모터 | 2 × 2 × 3.25 | 6 | 42 |
| propeller · 프로펠러 | 2 × 2 × 0.72 | 3 | 25 |
| boat · 모터보트 선체 | 4 × 6 × 1.20 | 12 | 150 |

- 표의 질량과 지지 한도는 게임용 단위다. 위에서 아래로 무게를 전달하며, 여러 지지대에는 돌기 수에 따라 무게를 분배한다. 정격을 넘으면 내구도가 감소한다. 예제에서 추와 상판의 합은 27이고 각 기둥이 13.5를 받아 정격 11의 약 123%가 된다. 하중을 그대로 두면 약 4.7초 뒤 무너진다.
- 충돌 속도와 상대 질량으로 충격을 계산한다. 결합 핀이 많을수록 충격에 견딘다. 망치는 남은 부품과 결합을 수리한다. 끊어진 결합은 다시 끼우고, 압괴로 사라진 기둥은 새로 설치한다.
- 보행 중 5.5m/s를 초과하는 부품 또는 해온의 이동 강체에 맞으면 초과 속도와 질량에 따라 피해와 밀려남을 받는다. 체력이 소진되면 시작점으로 돌아온다.
- 제어석, 최소 한 개의 배터리, 구동 부품은 하나의 조립체이자 하나의 전선망이어야 한다. 전선은 양방향이며 최대 13m다. 전선만 연결한 다른 탈것의 엔진은 추진력에 포함되지 않는다. 배선이나 결합이 끊기면 남아 있는 모터만 쓰며, 전원이 없으면 시동이 꺼진다.
- 차체마다 네 타이어의 접지를 검사한다. 여러 차체에 걸쳐 얹은 짐은 돌기, 지지 위치와 바퀴 접지에 따라 나눠 싣는다. 시동을 걸면 각 구동 엔진이 기본 0.36%p/s를 소모하고, 가속할 때 하중과 오르막에 따라 요구량이 증가한다. 속력은 질량당 구동력과 접지, 경사, 속도의 제곱에 비례하는 저항으로 결정된다. 내리막과 과적 상태에서는 제동력이 천천히 올라간다.
- 헬기는 전선이 연결된 로터 모터와 그 위에 직접 맞물린 프로펠러 한 세트당 최대 질량 48을 지지한다. 실제 양력은 회전수 비율의 제곱에 비례한다. 세트 수와 질량은 rotorPairs, liftCapacity, vehicleMass에서 확인한다.
- 모터보트의 부력은 물에 잠긴 선체들의 배수량을 합친다. 전원을 공급받는 각 선체의 후방 모터와 추가 구동 엔진이 추진한다. 무게가 늘면 흘수가 증가하며 바닥에 닿으면 저항이 커진다. hulls, marineMotors, draft, buoyancy에서 확인한다.
- 배터리는 최대 100이다. 일조량 100%에서 패널 한 장이 초당 0.65를 공급한다. 발전기는 연료 1당 3을 공급하며 최대 초당 8이다. 기본 연료통은 30, 발전기 저장 한도는 120이다. 충전 수요와 구동 수요가 없으면 연료 소비가 멈춘다.
- 프로젝트의 rules에서 `start`, `tick`과 함께 시뮬레이션 중 발생하는 `block_hit` 피격, `block_break` 파손, `block_risk` 경고 시작을 사용할 수 있다. actions에 CLI와 동일한 block 명령을 넣어 게임 동작을 구성한다.

## 재현과 범위

| 초기 상태에서 재생할 파일 | 확인할 결과 |
|---|---|
| [circuit.json](../examples/Blockyard/circuit.json) | 예비 차량 완성, 배선 3개 추가, 운전과 방전 |
| [route.json](../examples/Blockyard/route.json) | 빨간 차량 시동, 선회와 제동, 하차 |
| [overload.json](../examples/Blockyard/overload.json) · [collapse.json](../examples/Blockyard/collapse.json) | 초과 하중 경고, 두 기둥 압괴 후 상판 낙하 |
| [power.json](../examples/Blockyard/power.json) | 발전기 1초, 태양광 2초를 거쳐 cell이 13에서 약 22.3으로 충전 |
| [player-hit.json](../examples/Blockyard/player-hit.json) | 24m/s 블록에 맞아 체력이 약 51로 감소 |
| [meter.json](../examples/Blockyard/meter.json) · [relocate.json](../examples/Blockyard/relocate.json) · [nopack.json](../examples/Blockyard/nopack.json) | 충전, 이동 후 잔량 보존, 차량의 미장착 상태 |
| [grid.json](../examples/Blockyard/grid.json) | 패널 2개와 연료 발전기 2개의 합산 충전 |
| [bridge.json](../examples/Blockyard/bridge.json) · [crash.json](../examples/Blockyard/crash.json) | 높이 0.6m 블록 도로 주행과 벽 충돌 |
| [cargo.json](../examples/Blockyard/cargo.json) · [overweight.json](../examples/Blockyard/overweight.json) | 화물 헬기 두 로터와 한 로터 비교 |
| [ferry-single.json](../examples/Blockyard/ferry-single.json) · [ferry.json](../examples/Blockyard/ferry.json) · [ferry-boost.json](../examples/Blockyard/ferry-boost.json) · [ferry-loaded.json](../examples/Blockyard/ferry-loaded.json) | 선체 2개에 모터 1~3개, 추가 적재 비교 |
| [field.json](../examples/Blockyard/field.json) · [demo.json](../examples/Blockyard/demo.json) | 시험장 주행·비행·항해 비교 및 전체 시연. 장면마다 초기화하므로 별도 세션에서 재생한다. |

![모터 하나로 20% 경사를 오르는 8륜차](blocks-hill.png)

[내리막 제동](blocks-downhill.png) · [화물 헬기](blocks-cargo.png) · [쌍동선](blocks-ferry.png) · [단일 로터 헬기](blocks-flight.png) · [단일 선체](blocks-boat.png)

Windows x64 및 웹 브라우저에서 싱글 플레이를 지원한다. 월드당 활성 블록 최대 256개와 전선 2,048개를 지원한다. 중력·마찰·충격·Y축 회전은 물리 계산에 사용하고, 차체의 전후좌우 기울기는 시각적으로 표현한다. 현가장치, 로터 양력과 물의 부력은 게임용 근사 모델이다. 완전한 3축 전복, 회전날 간 충돌, 전선 장력과 전압·저항 해석은 지원하지 않는다.

물리와 명령 구현은 [blocks.hpp](../src/blocks.hpp), 모델은 [block_draw.inl](../src/block_draw.inl), HUD는 [block_hud.inl](../src/block_hud.inl)에 있다. [workshop.py](../examples/Blockyard/workshop.py)는 예제의 project.json과 효과음 네 개를 다시 생성하므로 수동으로 편집한 예제에는 주의해서 사용한다.
