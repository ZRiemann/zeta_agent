#ifndef ZETA_AGENT_MODEL_MODEL_PROVIDER_H
#define ZETA_AGENT_MODEL_MODEL_PROVIDER_H

#include <stop_token>

#include <zeta_agent/model/model_types.h>

namespace z::agent {

/** Provides normalized model completions to the Agent Loop. */
class model_provider {
public:
  virtual ~model_provider() = default;

  /** Completes one request or throws an exception with actionable context. */
  virtual model_response complete(
      const model_request &request, std::stop_token stop_token) = 0;
};

} // namespace z::agent

#endif // ZETA_AGENT_MODEL_MODEL_PROVIDER_H
