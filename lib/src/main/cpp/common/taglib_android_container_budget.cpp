#include "common/taglib_android_container_budget.h"

namespace taglib_android {
namespace {

thread_local ContainerBudgetState *activeContainerBudget = nullptr;

void fail(ContainerBudgetState &state, const char *name, const char *detail, int64_t actual, int64_t maximum) {
    if (state.resourceLimitExceeded) {
        return;
    }
    state.resourceLimitExceeded = true;
    state.resourceName = name;
    state.detail = detail;
    state.actualValue = actual;
    state.maximumValue = maximum;
}

} // namespace

ScopedContainerBudget::ScopedContainerBudget(ContainerBudgetState &state) noexcept
        : state_(&state), previous_(activeContainerBudget) {
    activeContainerBudget = state_;
}

ScopedContainerBudget::~ScopedContainerBudget() {
    activeContainerBudget = previous_;
}

bool ScopedContainerBudget::resourceLimitExceeded() const noexcept {
    return state_->resourceLimitExceeded;
}

const char *ScopedContainerBudget::resourceName() const noexcept {
    return state_->resourceName.c_str();
}

const char *ScopedContainerBudget::detail() const noexcept {
    return state_->detail.c_str();
}

unsigned int ScopedContainerBudget::totalItems() const noexcept {
    return state_->totalItems;
}

unsigned int ScopedContainerBudget::maxDepthReached() const noexcept {
    return state_->maxDepthReached;
}

bool containerBudgetCountTotal() {
    if (activeContainerBudget == nullptr) {
        return true;
    }
    ContainerBudgetState &state = *activeContainerBudget;
    if (state.resourceLimitExceeded) {
        return false;
    }
    ++state.totalItems;
    if (state.totalItems > state.limits.maxTotalContainerItems) {
        fail(state, "maxTotalContainerItems",
             "Container elements exceeded the session structure budget.",
             state.totalItems, state.limits.maxTotalContainerItems);
        return false;
    }
    return true;
}

bool containerBudgetCheckDeclared(unsigned int declaredCount) {
    if (activeContainerBudget == nullptr) {
        return true;
    }
    ContainerBudgetState &state = *activeContainerBudget;
    if (state.resourceLimitExceeded) {
        return false;
    }
    if (declaredCount > state.limits.maxTotalContainerItems) {
        fail(state, "maxTotalContainerItems",
             "A container declared more elements than the session structure budget allows.",
             declaredCount, state.limits.maxTotalContainerItems);
        return false;
    }
    return true;
}

bool containerBudgetCheckDepth(unsigned int depth) {
    if (activeContainerBudget == nullptr) {
        return true;
    }
    ContainerBudgetState &state = *activeContainerBudget;
    if (depth > state.maxDepthReached) {
        state.maxDepthReached = depth;
    }
    if (state.resourceLimitExceeded) {
        return false;
    }
    if (depth > state.limits.maxContainerDepth) {
        fail(state, "maxContainerDepth",
             "Container nesting exceeded the session depth budget.",
             depth, state.limits.maxContainerDepth);
        return false;
    }
    return true;
}

bool containerBudgetCheckLevel(unsigned int levelCount) {
    if (activeContainerBudget == nullptr) {
        return true;
    }
    ContainerBudgetState &state = *activeContainerBudget;
    if (state.resourceLimitExceeded) {
        return false;
    }
    if (levelCount > state.limits.maxContainerItemsPerLevel) {
        fail(state, "maxContainerItemsPerLevel",
             "A container level exceeded the per-element session budget.",
             levelCount, state.limits.maxContainerItemsPerLevel);
        return false;
    }
    return true;
}

} // namespace taglib_android
