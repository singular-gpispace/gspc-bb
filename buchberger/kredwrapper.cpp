#include "kredwrapper.hpp"

#include <kernel/GBEngine/kutil.h>
#include <kernel/ideals.h>

#include <type_traits>

namespace singular_buchberger
{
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

static void kNFWithReducerCleanup(kStrategy strat)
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
    omFreeSize((ADDRESS)strat->L, strat->Lmax * sizeof(LObject));
  }

  cleanT(strat);
  if (strat->T != NULL)
    omFreeSize((ADDRESS)strat->T, strat->tmax * sizeof(TObject));
  if (strat->R != NULL)
    omFreeSize((ADDRESS)strat->R, strat->tmax * sizeof(TObject*));
  if (strat->sevT != NULL)
    omFreeSize((ADDRESS)strat->sevT, strat->tmax * sizeof(unsigned long));
  delete strat;
}

poly kNFWithReducer(poly p, ideal reducers, int ecart,
                    std::vector<int> const& reducerEcarts,
                    int syzComp, bool redTail, bool homog, bool honey,
                    int* status)
{
  kStrategy strat;
  LObject h;
  poly result = NULL;
  int i;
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

  strat = new skStrategy;
  strat->syzComp = syzComp;
  strat->ak = id_RankFreeModule(reducers, currRing);
  if (pMaxComp(p) > strat->ak)
    strat->ak = pMaxComp(p);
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
  strat->noTailReduction = !redTail;

  strat->sl = -1;
  strat->tl = -1;
  strat->tmax = setmaxT;
  strat->T = initT();
  strat->R = initR();
  strat->sevT = initsevT();
  strat->Ll = -1;
  strat->Lmax = setmaxL;
  strat->L = initL(strat->Lmax);

  for (i = 0; i < IDELEMS(reducers); i++)
  {
    if (reducers->m[i] != NULL)
    {
      LObject reducer(kNFWithReducerCanonicalize(pCopy(reducers->m[i])), currRing);
      strat->initEcart(&reducer);
      if (!reducerEcarts.empty())
        reducer.ecart = reducerEcarts[i];
      reducer.SetShortExpVector();
      enterReducer(reducer, strat);
      reducer.Clear();
    }
  }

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

  kNFWithReducerCleanup(strat);
  if (status != NULL)
    *status = resultStatus;
  return result;
}
}
