#include <zeta_agent/runtime/agent_runtime.h>

#include <exception>
#include <utility>

namespace z::agent {
namespace {

agent_result cancelled_result(
    std::size_t model_rounds, std::size_t tool_calls) {
  return {
    .state = agent_run_state::cancelled,
    .error_message = "Agent run cancelled.",
    .model_rounds = model_rounds,
    .tool_calls = tool_calls,
  };
}

} // namespace

agent_runtime::agent_runtime(
    model_provider &provider, const tool_registry &tools) noexcept
    : provider_(provider), tools_(tools) {}

agent_result agent_runtime::run(
    const agent_request &request, std::stop_token stop_token) const {
  if (stop_token.stop_requested()) {
    return cancelled_result(0, 0);
  }
  if (request.limits.max_model_rounds == 0) {
    return {
      .state = agent_run_state::budget_exhausted,
      .error_message = "max_model_rounds must be greater than zero.",
    };
  }

  model_request model_request_value {
    .model = request.model,
    .tools = tools_.specifications(),
  };
  if (!request.system_prompt.empty()) {
    model_request_value.messages.push_back({
      .role = message_role::system,
      .content = request.system_prompt,
    });
  }
  model_request_value.messages.push_back({
    .role = message_role::user,
    .content = request.input,
  });

  std::size_t model_rounds = 0;
  std::size_t tool_calls = 0;

  try {
    while (model_rounds < request.limits.max_model_rounds) {
      if (stop_token.stop_requested()) {
        return cancelled_result(model_rounds, tool_calls);
      }

      auto response = provider_.complete(model_request_value, stop_token);
      ++model_rounds;
      if (stop_token.stop_requested()) {
        return cancelled_result(model_rounds, tool_calls);
      }

      if (response.tool_calls.empty()) {
        return {
          .state = agent_run_state::completed,
          .content = std::move(response.content),
          .model_rounds = model_rounds,
          .tool_calls = tool_calls,
        };
      }

      model_request_value.messages.push_back({
        .role = message_role::assistant,
        .content = std::move(response.content),
        .tool_calls = response.tool_calls,
      });

      for (const auto &call : response.tool_calls) {
        if (stop_token.stop_requested()) {
          return cancelled_result(model_rounds, tool_calls);
        }
        if (tool_calls >= request.limits.max_tool_calls) {
          return {
            .state = agent_run_state::budget_exhausted,
            .error_message = "Agent tool-call budget exhausted.",
            .model_rounds = model_rounds,
            .tool_calls = tool_calls,
          };
        }

        const auto selected_tool = tools_.find(call.name);
        if (!selected_tool) {
          return {
            .state = agent_run_state::failed,
            .error_message = "Model requested an unregistered tool: " + call.name,
            .model_rounds = model_rounds,
            .tool_calls = tool_calls,
          };
        }

        const auto result = selected_tool->invoke(call.arguments_json, stop_token);
        ++tool_calls;
        if (!result.succeeded) {
          return {
            .state = agent_run_state::failed,
            .error_message = result.error_message.empty()
                ? "Tool invocation failed: " + call.name
                : result.error_message,
            .model_rounds = model_rounds,
            .tool_calls = tool_calls,
          };
        }

        model_request_value.messages.push_back({
          .role = message_role::tool,
          .content = result.content,
          .name = call.name,
          .tool_call_id = call.id,
        });
      }
    }
  } catch (const std::exception &error) {
    return {
      .state = agent_run_state::failed,
      .error_message = error.what(),
      .model_rounds = model_rounds,
      .tool_calls = tool_calls,
    };
  }

  return {
    .state = agent_run_state::budget_exhausted,
    .error_message = "Agent model-round budget exhausted.",
    .model_rounds = model_rounds,
    .tool_calls = tool_calls,
  };
}

} // namespace z::agent
