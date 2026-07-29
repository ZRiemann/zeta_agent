#ifndef ZETA_AGENT_RUNTIME_AGENT_RUNTIME_H
#define ZETA_AGENT_RUNTIME_AGENT_RUNTIME_H

#include <cstddef>
#include <stop_token>
#include <string>

#include <zeta_agent/model/model_provider.h>
#include <zeta_agent/tool/tool.h>

namespace z::agent {

/** Identifies the terminal state of one Agent Loop run. */
enum class agent_run_state {
  completed,
  failed,
  cancelled,
  budget_exhausted,
};

/** Bounds model and tool work performed by one Agent Loop run. */
struct agent_run_limits {
  std::size_t max_model_rounds {8};
  std::size_t max_tool_calls {16};
};

/** Contains one host-submitted agent request. */
struct agent_request {
  std::string model;
  std::string system_prompt;
  std::string input;
  agent_run_limits limits;
};

/** Contains the normalized result and resource usage of one Agent Loop run. */
struct agent_result {
  agent_run_state state {agent_run_state::failed};
  std::string content;
  std::string error_message;
  std::size_t model_rounds {0};
  std::size_t tool_calls {0};
};

/** Runs a bounded provider/tool loop while preserving host-owned policy boundaries. */
class agent_runtime {
public:
  /** Creates a runtime using non-owning provider and registry references. */
  agent_runtime(model_provider &provider, const tool_registry &tools) noexcept;

  /** Runs one request synchronously until completion, cancellation, or budget exhaustion. */
  agent_result run(
      const agent_request &request, std::stop_token stop_token = {}) const;

private:
  model_provider &provider_;
  const tool_registry &tools_;
};

} // namespace z::agent

#endif // ZETA_AGENT_RUNTIME_AGENT_RUNTIME_H
