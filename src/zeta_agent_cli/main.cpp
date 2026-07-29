#include <iostream>
#include <stop_token>
#include <string>
#include <utility>

#include <zeta_agent/runtime/agent_runtime.h>
#include <zpp/spdlog.h>

namespace {

/** Provides deterministic output for the scaffold smoke test. */
class echo_model_provider final : public z::agent::model_provider {
public:
  z::agent::model_response complete(
      const z::agent::model_request &request,
      std::stop_token stop_token) override {
    if (stop_token.stop_requested()) {
      return {};
    }

    std::string content = "zeta_agent v0.1.0 scaffold received ";
    content += std::to_string(request.messages.size());
    content += " message(s). Provider adapters are not implemented yet.";
    return {.content = std::move(content)};
  }
};

} // namespace

int main(int argc, char **argv) {
  const std::string input = argc > 1 ? argv[1] : "Describe the current scaffold.";

  echo_model_provider provider;
  z::agent::tool_registry tools;
  const z::agent::agent_runtime runtime(provider, tools);
  const auto result = runtime.run({
    .model = "echo",
    .system_prompt = "You are a local architecture smoke-test provider.",
    .input = input,
  });

  if (result.state != z::agent::agent_run_state::completed) {
    spd_err("[zeta-agent-cli] run failed: {}", result.error_message);
    return 1;
  }

  spd_inf(
      "[zeta-agent-cli] completed; model_rounds={}; tool_calls={}",
      result.model_rounds,
      result.tool_calls);
  std::cout << result.content << '\n';
  return 0;
}
