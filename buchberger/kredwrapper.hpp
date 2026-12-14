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

// Incremental reducer state owned by one compute worker.  Reducers are kept in
// Singular's T/R strategy data: T is sorted for reduction, while R preserves
// insertion order and therefore provides stable generator indices.
struct kNFReducerStrategy;

kNFReducerStrategy* kNFReducerStrategyCreate(bool homog, bool honey);
void kNFReducerStrategyDestroy(kNFReducerStrategy* reducers);
int kNFReducerStrategySize(kNFReducerStrategy const* reducers);
bool kNFReducerStrategyAdd(kNFReducerStrategy* reducers, poly reducer,
                           int ecart);
poly kNFReducerStrategyGenerator(kNFReducerStrategy const* reducers,
                                 int index);

// The incremental strategy takes ownership of each polynomial passed to Add.
// Per-normal-form scratch state is cleared after every call, but the reducer
// tables remain live and can be extended before the next call.
poly kNFWithReducer(poly p, kNFReducerStrategy* reducers, int ecart,
                    int syzComp, bool redTail, int* status);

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
