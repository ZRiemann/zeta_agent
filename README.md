# zeta_agent - C++ First Agent Runtime

[Documentation](doc/readme.org)

`zeta_agent` is the ZetaX application repository for a C++20-first, model-provider-neutral, tool-using, resource-aware, and auditable personal agent runtime.

The project follows ZetaX ownership boundaries:

- `zpp` owns reusable C++ infrastructure and third-party wrappers.
- `zsa` owns deployment, host topology, secrets distribution, and operational automation.
- `zeta_agent` owns agent-specific runtime behavior, resource models, provider adapters, tool orchestration, memory policy, and product integration.

The initial `v0.1.0` branch is an architecture scaffold. It contains a minimal synchronous Agent Loop, typed provider/tool boundaries, a resource-management model, a build entry, unit tests, resource-layout examples, and the overall design document.

## Quick start

Use zeta_forge v2.0.0 and zpp v2.0.0 under the same [installation root](BUILD.org). For Release, replace `debug` with `release` in every command.

``` bash
cd "$ZETAX_ROOT/zeta_forge"
./zbuild.py install deps --profile debug

cd "$ZETAX_ROOT/zpp"
./zbuild.py install zpp --profile debug

cd "$ZETAX_ROOT/zeta_agent"
./zbuild.py build --profile debug
./zbuild.py run --profile debug zeta_agent_cli
```

## Directory structure

- `builder/` : zeta_agent-specific ZetaX build entry logic
- `doc/` contains the English project guides.
- `include/zeta_agent/` : public C++ interfaces
- `resources/` : source-controlled default resource manifests, prompts, and policies
- `src/core/` : agent runtime implementation
- `src/zeta_agent_cli/` : local smoke-test host application
- `tests/` : deterministic unit and integration tests

## Current boundaries

- No model SDK or inference engine is embedded in `v0.1.0`.
- Provider adapters will consume local or remote services through reusable `zpp` interfaces.
- Deployment scripts do not belong in this repository; they will be added under `zsa/deploy`.
- The checked-in resources are development defaults, not host secrets or private user data.

# Current build contract

See [Unified build entry, defaults and verification scope](BUILD.org).
