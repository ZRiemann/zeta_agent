#include <memory>
#include <stdexcept>
#include <stop_token>
#include <string>

#include <zeta_agent/runtime/agent_runtime.h>

namespace {

void require(bool condition, const char *message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

/** Echoes arguments for deterministic Agent Loop tests. */
class echo_tool final : public z::agent::tool {
public:
  const z::agent::tool_specification &specification() const noexcept override {
    return specification_;
  }

  z::agent::tool_result invoke(
      std::string_view arguments_json, std::stop_token) override {
    return {
      .succeeded = true,
      .content = std::string(arguments_json),
    };
  }

private:
  z::agent::tool_specification specification_ {
    .name = "echo",
    .description = "Echo JSON arguments.",
    .parameters_json_schema = R"({"type":"object"})",
  };
};

/** Produces one tool call followed by a final answer. */
class tool_call_provider final : public z::agent::model_provider {
public:
  z::agent::model_response complete(
      const z::agent::model_request &request, std::stop_token) override {
    ++calls_;
    if (calls_ == 1) {
      require(request.tools.size() == 1, "registered tool schema was not forwarded");
      return {
        .tool_calls = {{
          .id = "call-1",
          .name = "echo",
          .arguments_json = R"({"value":"ok"})",
        }},
      };
    }

    require(request.messages.back().role == z::agent::message_role::tool,
        "tool result was not appended to the model conversation");
    return {.content = "completed"};
  }

private:
  int calls_ {0};
};

void test_tool_loop_completes() {
  tool_call_provider provider;
  z::agent::tool_registry tools;
  require(tools.register_tool(std::make_shared<echo_tool>()),
      "tool registration should succeed");

  const z::agent::agent_runtime runtime(provider, tools);
  const auto result = runtime.run({
    .model = "test",
    .input = "use echo",
  });

  require(result.state == z::agent::agent_run_state::completed,
      "agent run should complete");
  require(result.content == "completed", "final content should be preserved");
  require(result.model_rounds == 2, "agent should use two model rounds");
  require(result.tool_calls == 1, "agent should invoke one tool");
}

void test_zero_model_budget_is_rejected() {
  tool_call_provider provider;
  z::agent::tool_registry tools;
  const z::agent::agent_runtime runtime(provider, tools);

  const auto result = runtime.run({
    .model = "test",
    .input = "no run",
    .limits = {.max_model_rounds = 0, .max_tool_calls = 1},
  });

  require(result.state == z::agent::agent_run_state::budget_exhausted,
      "zero model budget should be rejected");
}

} // namespace

int main() {
  test_tool_loop_completes();
  test_zero_model_budget_is_rejected();
  return 0;
}
