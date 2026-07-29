#ifndef ZETA_AGENT_MODEL_MODEL_TYPES_H
#define ZETA_AGENT_MODEL_MODEL_TYPES_H

#include <cstddef>
#include <string>
#include <vector>

namespace z::agent {

/** Identifies the semantic role of one model-visible message. */
enum class message_role {
  system,
  user,
  assistant,
  tool,
};

/** Describes one tool schema exposed to a model provider. */
struct tool_specification {
  std::string name;
  std::string description;
  std::string parameters_json_schema;
};

/** Describes one model-requested tool invocation. */
struct tool_call {
  std::string id;
  std::string name;
  std::string arguments_json;
};

/** Stores one normalized conversation message. */
struct message {
  message_role role {message_role::user};
  std::string content;
  std::string name;
  std::string tool_call_id;
  std::vector<tool_call> tool_calls;
};

/** Contains a provider-neutral model completion request. */
struct model_request {
  std::string model;
  std::vector<message> messages;
  std::vector<tool_specification> tools;
};

/** Contains a provider-neutral model completion response. */
struct model_response {
  std::string content;
  std::vector<tool_call> tool_calls;
  std::size_t input_tokens {0};
  std::size_t output_tokens {0};
};

} // namespace z::agent

#endif // ZETA_AGENT_MODEL_MODEL_TYPES_H
