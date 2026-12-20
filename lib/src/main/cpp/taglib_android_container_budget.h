#ifndef TAGLIB_ANDROID_CONTAINER_BUDGET_H
#define TAGLIB_ANDROID_CONTAINER_BUDGET_H

#include <string>

namespace taglib_android {

// Session-scoped limits for container structures parsed during admission.
// Values are provisional until measured against the real and adversarial corpus.
struct ContainerBudgetLimits final {
    unsigned int maxContainerDepth = 32;
    unsigned int maxContainerItemsPerLevel = 4096;
    unsigned int maxTotalContainerItems = 16384;
};

struct ContainerBudgetState final {
    ContainerBudgetLimits limits;
    unsigned int totalItems = 0;
    unsigned int maxDepthReached = 0;
    bool resourceLimitExceeded = false;
    std::string resourceName;
    std::string detail;
};

// Installs a thread-local container budget while TagLib constructs a parser.
class ScopedContainerBudget final {
public:
    explicit ScopedContainerBudget(ContainerBudgetLimits limits = {}) noexcept;
    ~ScopedContainerBudget();
    ScopedContainerBudget(const ScopedContainerBudget &) = delete;
    ScopedContainerBudget &operator=(const ScopedContainerBudget &) = delete;

    bool resourceLimitExceeded() const noexcept;
    const char *resourceName() const noexcept;
    const char *detail() const noexcept;
    unsigned int totalItems() const noexcept;
    unsigned int maxDepthReached() const noexcept;

private:
    ContainerBudgetState state_;
    ContainerBudgetState *previous_;
};

// Admission hooks consulted by the patched TagLib container parsers. Each
// returns true when processing may continue. When no budget is active they
// return true so TagLib's own upstream limits remain the backstop.
bool containerBudgetCountTotal();
bool containerBudgetCheckDeclared(unsigned int declaredCount);
bool containerBudgetCheckDepth(unsigned int depth);
bool containerBudgetCheckLevel(unsigned int levelCount);

} // namespace taglib_android

#endif // TAGLIB_ANDROID_CONTAINER_BUDGET_H
