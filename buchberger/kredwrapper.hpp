#pragma once

#include <kernel/structs.h>

#include <vector>

namespace singular_buchberger
{
enum kNFWithReducerStatus
{
  K_NF_WITH_REDUCER_INVALID = -2,
  K_NF_WITH_REDUCER_INCOMPLETE = -1,
  K_NF_WITH_REDUCER_ZERO = 0,
  K_NF_WITH_REDUCER_NONZERO = 1
};

// Supports field coefficients; the caller must satisfy the reducer's ordering
// assumptions. A negative ecart derives the input ecart; reducerEcarts is
// either empty (derive all ecarts) or indexed by ideal slot. redTail controls
// the second pass; homog and honey override the BBA strategy defaults.
// Other options use Singular's global option bits. INCOMPLETE means work was deferred.
poly kNFWithReducer(poly p, ideal reducers, int ecart,
                    std::vector<int> const& reducerEcarts,
                    int syzComp, bool redTail, bool homog, bool honey,
                    int* status);
}
