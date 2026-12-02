# NeonRacing | Native Unreal Engine engineering portfolio
HRP Tech Advisors · The Real Established Portal · DJTP · Sean J. Smith

## Demonstrated source work
Native runtime module, input bindings, chase camera, collision-aware kinematic movement, procedural blockout, ordered race progression, HUD, renderer settings, build and test scripts. Race progression is extracted into a deterministic model with two engine automation tests.

## Architecture
ANRGameMode assembles the test environment; ANRCar handles player input, movement and checkpoint detection; FNRRaceProgress owns ordered checkpoint transitions and clock state; ANRHUD reads public state without mutating it.

## Reproduce
Use Unreal Engine 5.8 with Visual Studio C++ game development workload. From this directory run Scripts/Test-Windows.ps1, then Build-Windows.ps1. Inspect Saved/TestReport and the packaging log. Launch the package and manually verify controls, track, collisions and race completion.

## Evidence status
Source committed; native build, tests, packaged executable, capture footage and performance figures not yet verified. Do not describe this as a released AAA title. Primitive geometry and kinematic movement are placeholders. Native 8K/120 is a stretch objective, not an achieved benchmark.

## Attribution
The separate web project is a LibreCorsa fork, with its own AGPL source and third-party asset obligations. This native prototype uses original project code and Unreal Engine primitives; no upstream game assets are imported. Development used AI-assisted coding. Review and understand each subsystem before representing it as personal engineering experience. No affiliation with target employers is claimed.
