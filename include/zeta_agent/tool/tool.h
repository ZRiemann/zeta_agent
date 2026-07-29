#ifndef ZETA_AGENT_TOOL_TOOL_H
#define ZETA_AGENT_TOOL_TOOL_H

#include <memory>
#include <shared_mutex>
#include <stop_token>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <zeta_agent/model/model_types.h>

namespace z::agent {

/** Contains the normalized outcome of one tool invocation. */
struct tool_result {
  bool succeeded {false};
  std::string content;
  std::string error_message;
};

/** Defines one host-controlled tool implementation. */
class tool {
public:
  virtual ~tool() = default;

  /** Returns the stable schema exposed to model providers. */
  virtual const tool_specification &specification() const noexcept = 0;

  /** Invokes the tool with provider-supplied JSON arguments. */
  virtual tool_result invoke(
      std::string_view arguments_json, std::stop_token stop_token) = 0;
};

/** Owns registered tools and provides thread-safe lookup snapshots. */
class tool_registry {
public:
  /** Registers a tool and returns false when its name already exists. */
  bool register_tool(std::shared_ptr<tool> value);

  /** Finds a tool by stable name. */
  std::shared_ptr<tool> find(std::string_view name) const;

  /** Returns a stable copy of all model-visible schemas. */
  std::vector<tool_specification> specifications() const;

private:
  mutable std::shared_mutex mutex_;
  std::unordered_map<std::string, std::shared_ptr<tool>> tools_;
};

} // namespace z::agent

#endif // ZETA_AGENT_TOOL_TOOL_H
