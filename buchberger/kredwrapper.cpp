#include "kredwrapper.hpp"

#include <kernel/GBEngine/kutil.h>
#include <kernel/ideals.h>

#include <type_traits>

namespace singular_buchberger
{
struct kNFReducerStrategy
{
  kStrategy strat;
};

template <typename Reducer>
static void enterReducer(Reducer& reducer, kStrategy strat)
{
  // Singular 4.3 takes the reducer by reference; newer versions take a pointer.
  if constexpr (std::is_invocable_v<decltype(&enterT), Reducer*, kStrategy, int>)
    enterT(&reducer, strat);
  else
    enterT(reducer, strat);
}

static poly kNFWithReducerCanonicalize(poly p)
{
  if (p == NULL)
    return NULL;

  if (TEST_OPT_INTSTRATEGY)
  {
    LObject normalized(p, currRing);
    normalized.pCleardenom();
    p = normalized.p;
    normalized.Clear();
  }
  else
  {
    pNorm(p);
  }

  return p;
}

static void kNFWithReducerClearScratch(kStrategy strat)
{
  int i;

  if (strat->L != NULL)
  {
    for (i = 0; i <= strat->Ll; i++)
    {
      if (strat->L[i].lcm != NULL)
        kDeleteLcm(&strat->L[i]);
      if (strat->L[i].sig != NULL)
      {
        if (pGetCoeff(strat->L[i].sig) != NULL)
          pLmDelete(strat->L[i].sig);
        else
          pLmFree(strat->L[i].sig);
      }
      strat->L[i].Delete();
    }
  }
  strat->Ll = -1;
  strat->overflow = FALSE;
}

static void kNFWithReducerCleanup(kStrategy strat)
{
  kNFWithReducerClearScratch(strat);

  if (strat->L != NULL)
    omFreeSize((ADDRESS)strat->L, strat->Lmax * sizeof(LObject));

  cleanT(strat);
  if (strat->T != NULL)
    omFreeSize((ADDRESS)strat->T, strat->tmax * sizeof(TObject));
  if (strat->R != NULL)
    omFreeSize((ADDRESS)strat->R, strat->tmax * sizeof(TObject*));
  if (strat->sevT != NULL)
    omFreeSize((ADDRESS)strat->sevT, strat->tmax * sizeof(unsigned long));
  delete strat;
}

kNFReducerStrategy* kNFReducerStrategyCreate(bool homog, bool honey)
{
  if (currRing == NULL || rField_is_Ring(currRing))
    return NULL;

  kNFReducerStrategy* reducers = new kNFReducerStrategy;
  kStrategy strat = new skStrategy;
  reducers->strat = strat;

  strat->syzComp = 0;
  strat->ak = 1;
  strat->homog = homog;
  strat->LazyPass = rField_has_simple_inverse(currRing) ? 20 : 2;
  strat->LazyDegree = 1;
  strat->kAllAxis = (currRing->ppNoether != NULL);
  strat->kNoether = pCopy(currRing->ppNoether);

  initBuchMoraCrit(strat);
  strat->homog = homog;
  strat->honey = honey;
  initBuchMoraPos(strat);
  initBba(strat);

  strat->sl = -1;
  strat->tl = -1;
  strat->tmax = setmaxT;
  strat->T = initT();
  strat->R = initR();
  strat->sevT = initsevT();
  strat->Ll = -1;
  strat->Lmax = setmaxL;
  strat->L = initL(strat->Lmax);

  return reducers;
}

void kNFReducerStrategyDestroy(kNFReducerStrategy* reducers)
{
  if (reducers == NULL)
    return;
  kNFWithReducerCleanup(reducers->strat);
  delete reducers;
}

int kNFReducerStrategySize(kNFReducerStrategy const* reducers)
{
  if (reducers == NULL)
    return 0;
  return reducers->strat->tl + 1;
}

bool kNFReducerStrategyAdd(kNFReducerStrategy* reducers, poly reducer,
                           int ecart)
{
  if (reducers == NULL || reducer == NULL)
    return false;

  kStrategy strat = reducers->strat;
  reducer = kNFWithReducerCanonicalize(reducer);
  strat->ak = si_max(strat->ak, static_cast<int>(pMaxComp(reducer)));

  LObject entry(reducer, currRing);
  strat->initEcart(&entry);
  if (ecart >= 0)
    entry.ecart = ecart;
  entry.SetShortExpVector();
  enterReducer(entry, strat);
  entry.Clear();
  return true;
}

poly kNFReducerStrategyGenerator(kNFReducerStrategy const* reducers,
                                 int index)
{
  if (reducers == NULL || index < 0 || index >= kNFReducerStrategySize(reducers))
    return NULL;
  TObject* reducer = reducers->strat->R[index];
  return reducer == NULL ? NULL : reducer->p;
}

poly kNFWithReducer(poly p, kNFReducerStrategy* reducers, int ecart,
                    int syzComp, bool redTail, int* status)
{
  LObject h;
  poly result = NULL;
  int reducerStatus;
  int resultStatus;

  if (status != NULL)
    *status = K_NF_WITH_REDUCER_INVALID;
  if (p == NULL)
  {
    if (status != NULL)
      *status = K_NF_WITH_REDUCER_ZERO;
    return NULL;
  }
  if (currRing == NULL || rField_is_Ring(currRing) || reducers == NULL)
    return NULL;
  if (kNFReducerStrategySize(reducers) == 0)
  {
    if (status != NULL)
      *status = K_NF_WITH_REDUCER_NONZERO;
    return kNFWithReducerCanonicalize(pCopy(p));
  }

  kStrategy strat = reducers->strat;
  kNFWithReducerClearScratch(strat);
  strat->syzComp = syzComp;
  strat->ak = si_max(strat->ak, static_cast<int>(pMaxComp(p)));
  strat->noTailReduction = !redTail;

  h.p = kNFWithReducerCanonicalize(pCopy(p));
  strat->initEcart(&h);
  if (ecart >= 0)
    h.ecart = ecart;
  h.SetShortExpVector();

  reducerStatus = strat->red(&h, strat);
  if (reducerStatus == 1)
  {
    if (!h.IsNull())
    {
      result = h.GetP();
      result = kNFWithReducerCanonicalize(result);
      if (result != NULL && redTail)
      {
        LObject tail(result, currRing);
        tail.SetShortExpVector();
        tail.p = redtailBba(&tail, strat->tl, strat, TRUE,
                            TEST_OPT_INTSTRATEGY && !TEST_OPT_CONTENTSB);
        result = tail.GetP();
        tail.Clear();
        result = kNFWithReducerCanonicalize(result);
      }
    }
    h.Clear();
    resultStatus = (result == NULL)
      ? K_NF_WITH_REDUCER_ZERO
      : K_NF_WITH_REDUCER_NONZERO;
  }
  else
  {
    h.Delete();
    resultStatus = (reducerStatus == 0)
      ? K_NF_WITH_REDUCER_ZERO
      : K_NF_WITH_REDUCER_INCOMPLETE;
  }

  kNFWithReducerClearScratch(strat);
  if (status != NULL)
    *status = resultStatus;
  return result;
}

poly kNFWithReducer(poly p, ideal reducers, int ecart,
                    std::vector<int> const& reducerEcarts,
                    int syzComp, bool redTail, bool homog, bool honey,
                    int* status)
{
  int i;

  if (status != NULL)
    *status = K_NF_WITH_REDUCER_INVALID;
  if (p == NULL)
  {
    if (status != NULL)
      *status = K_NF_WITH_REDUCER_ZERO;
    return NULL;
  }
  if (currRing == NULL || rField_is_Ring(currRing))
    return NULL;
  if (reducers != NULL && !idIs0(reducers) && !reducerEcarts.empty()
      && reducerEcarts.size()
          < static_cast<std::vector<int>::size_type>(IDELEMS(reducers)))
    return NULL;
  if (reducers == NULL || idIs0(reducers))
  {
    if (status != NULL)
      *status = K_NF_WITH_REDUCER_NONZERO;
    return kNFWithReducerCanonicalize(pCopy(p));
  }

  kNFReducerStrategy* incremental = kNFReducerStrategyCreate(homog, honey);
  if (incremental == NULL)
    return NULL;
  incremental->strat->ak = si_max(
    incremental->strat->ak,
    static_cast<int>(id_RankFreeModule(reducers, currRing)));

  for (i = 0; i < IDELEMS(reducers); i++)
  {
    if (reducers->m[i] != NULL)
    {
      int reducerEcart = reducerEcarts.empty() ? -1 : reducerEcarts[i];
      kNFReducerStrategyAdd(incremental, pCopy(reducers->m[i]), reducerEcart);
    }
  }

  poly result = kNFWithReducer(
    p, incremental, ecart, syzComp, redTail, status);
  kNFReducerStrategyDestroy(incremental);
  return result;
}
}
