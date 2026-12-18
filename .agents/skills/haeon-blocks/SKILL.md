---
name: haeon-blocks
description: 해온 블럭에서 부품과 전선망을 조립하고 충돌·하중·주행을 재현해 Windows 게임을 빌드할 때 사용한다.
---

# 해온 블럭

이 스킬 디렉터리에서 세 단계 위가 키트 루트다. Python 3.11 이상이 필요하다. 모든 명령은 여기서 `.\haeon.cmd`로 실행한다. 프로젝트를 먼저 복제해 예제 원본을 보존한다.


- `deck-work.json`으로 공중 하차 후 옆 발판에서 좌클릭 조립과 우클릭 수리를 시험한다. `state.standingBlock`이 `pilot`, `walkway`, `built1` 순서로 바뀌고 `blocks.parts`의 `built1.hp`가 수리 후 1로 돌아오는지 확인한다.
- `ride-deck.json`은 차와 배 각각에서 정지한 플레이어의 발밑 기준 상대 좌표가 유지되고, 걸어서 `deckL`에서 `deckR`로 건너갈 때 `state.health`가 100인지 검사한다. 웹판은 마우스로 입장한 뒤 잠금, 1·2·3 도구 전환, 휠 클릭 부품 선택 후 잠금 복귀도 확인한다.
- `{"op":"block","cmd":"slot","slot":3}`은 전선을 선택한다. 모바일 망치 버튼은 `{"op":"step","buttons":["1","MMB"]}`, 보라색 가로보 적용은 `{"op":"step","buttons":["LMB","Paint6"],"hover":2}`로 재현한다. 색상은 Paint0부터 Paint6까지, 부품은 카탈로그의 0번부터 시작한다.
- `{"op":"step","buttons":["Travel"],"hover":3}`은 시험장 이동에서 헬기장을 선택한다. 번호 0~4는 작업장, 경사, 평지, 헬기장, 부두 순서다.

- `hover.json`에서 `{"op":"step","use":true,"holdE":true,"frames":40}`은 시동을 유지한 채 하차한다. 공중에서는 `driver`가 비고 `standingSeat`가 조종대 ID가 된다. `hoverActive`, `hoverHeight`, 배터리 잔량을 확인하고 `use: true`로 재탑승한다. CLI의 `block exit`도 같은 하차 규칙을 쓴다.

- `solar-flight.json`은 좌우에 90도로 장착한 태양광 패널과 동체를 함께 선회시킨다. 각 부품의 장착 각도 차이는 유지하고 `frameYaw`, `pitch`, `bank`는 같아야 한다.

- 운반 중에는 `blocks.heldPose`와 `blocks.placementPreview`를 구분한다. 후자의 모든 부품에 대해 LMB 후 좌표와 각도를 대조한다. `state.placementValid`로 가능 여부를 확인한다. 재현은 `carry-guide.json`을 사용한다.
- `motor-stack.json`과 `tandem.json`으로 구동 모터 4개, 차대 접속 수, 전력 소모와 손상 수를 점검한다. 같은 열의 결합된 구동 엔진은 전력선을 공유한다.
- `web .\Yard --quality medium --out .\WebBuild`으로 웹 빌드를 만든다. 로컬 점검은 `python -m http.server 8080 --bind 127.0.0.1 --directory WebBuild`으로 실행한다. C++ 변경 후에는 Emscripten 환경에서 `rebuild-web`을 먼저 실행한다.

- 기본 제목을 유지하면 `build .\Yard --quality high --out .\Windows`가 작업표시줄 아이콘이 내장된 `해온 블럭.exe`를 만든다. 실행 파일 경로는 빌드 결과의 `executable`을 사용한다.

- [블록 조립·전력망·하중 가이드](../../../docs/blocks.md)를 참고한다. `init .\Yard --template blockyard`로 독립 작업장을 만든다. Windows x64에서 `run .\Yard --quality high`로 실행한다.
- `simulate .\Yard --ops "@.\Yard\circuit.json" --save .\car.json`으로 예비 차량을 조립하고, `snapshot.state.running`과 속도, 배터리 잔량을 확인한다. 작업을 이어갈 때는 `--load .\car.json`을 준다. 새 명령은 `{"op":"block","cmd":"..."}` 형식이다.
- `grab`으로 조립체 전체를 든다. 한 부품만 뽑을 때는 `single:true`를 준다. `attach`에는 아래쪽 부품의 id, 돌기 번호 stud, 손에 든 부품의 구멍 번호 socket을 준다. `snapshot.blocks.links`의 sockets와 hp, 별도 wires 배열로 기계 결합과 배선을 확인한다.
- `overload.json`, `collapse.json`, `player-hit.json`, `power.json`을 각각 초기 상태에서 재생해 경고·압괴·피격·충전을 확인한다. `record`에 `demo.json`을 주면 실제 렌더러로 장면별 플레이를 기록한다.

- `attach`에 `below:true`를 주면 위쪽 id의 socket과 손에 든 부품의 stud를 연결한다. `slot`, `recipe`, `disassemble`, `build`, `aim`, `throw`, `cancel`, `bat`으로 도구와 투척을 조작한다. 버튼 재현 시 `{"op":"step","buttons":["G"],"holdG":true,"frames":60}` 다음에 RMB를 주면 취소, 생략하면 발사한다.
- `{"op":"block","cmd":"monitor","id":"cell","on":true}`로 계기판을 고정한다. meter, relocate, nopack, grid 예제로 `snapshot.state`의 batteryId, hasCell, batteryLinked, charge, chargeRate, drainRate, netRate, generationCapacity를 비교한다. 부품의 hp는 내구도다. 개별 발전량은 parts의 output과 ratedOutput을 확인한다.
- 여러 배터리는 같은 전선망에 연결한다. `battery-bank.json`, `battery-drive.json`, `battery-pages.json`으로 분산 충전·소비와 페이지 이동을 재현한다. `snapshot.state`의 totalCharge, totalCapacity, chargePercent, netPercentRate가 전체 값이다. batteries에 모든 개별 ID, charge, chargeRate, drainRate, netRate가 들어 있다. charge는 batteryId에 해당하는 개별 값이며, N 버튼으로 계기판의 다음 네 개를 본다.
- 시동에는 기계 결합과 전선망이 모두 필요하다. 여러 차대를 긴 상판으로 잇고 각 차대와 구동 엔진(engine)을 제어석·배터리에 배선한다. 헬기는 로터 모터(motor)마다 프로펠러(propeller)를 네 돌기로 결합한다. 보트는 각 선체(boat)의 후방 모터와 추가 구동 엔진을 배선한다.
- `single.json`, `flat.json`, `loaded.json`은 같은 차로 120프레임 가속한다. hill, hill-twin, downhill은 경사 시험이다. vehicleMass, motors, groundedWheels, roadGrade, brakePressure, speed, topSpeed를 비교하고 각 차체의 supportedMass를 읽는다. 속도 단위는 m/s다.
- cargo와 overweight는 화물 헬기 비교다. rotorPairs, liftCapacity와 altitude를 확인한다. ferry-single, ferry, ferry-boost, ferry-loaded는 쌍동선 비교다. marineMotors, hulls, draft와 drainRate를 확인한다. `record .\Yard --ops "@.\Yard\demo.json" --size 1280x720 --fps 30 --timeout 480 --out .\Frames`로 전체 시연을 기록한다.
- 1번 망치, 2번 배트 두 도구가 있다. `select`에 kind를 주면 망치에 부품을 기억한다. 망치로 LMB 배치, RMB 수리, MMB 부품 선택, C 색상, WheelUp/Down 회전이다. 운반 중 LMB는 조준 지점 배치, F는 내려놓기다. `hammer.json`에서 손으로 옮긴 전후의 부품 수와 hammerPart를 비교한다.
- V는 전선 모드 토글이다. LMB 또는 E로 양쪽 단자를 고르고 강조된 전선에 RMB를 눌러 제거한다. `wiring.json`으로 wirePort, source, wireAim과 cables 변화를 확인한다.
- 게임은 빈손으로 M을 눌러 시험장을 순환하고 E로 탑승·시동, E 길게 하차한다. 망치 휠 클릭으로 작업대, Esc로 도움말 메뉴를 연다.

