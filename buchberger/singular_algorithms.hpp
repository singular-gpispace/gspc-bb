#pragma once

#include <string>
#include <stdexcept>
#include <unordered_map>
#include <utility>

#include <interface/buchberger_interface.hpp> // for GpiVariant,GpiList,... types

#include <boost/variant.hpp>
#include <vector>



template<typename K, typename V, typename Compare>
class PriorityQueue {
  // iterable container holding elements of type pair<K,V> sorted with respect to Compare with logarithmic insertion/removal and average constant time access by a key (of type K)
private:
    using SetType = std::set<std::pair<K,V>, Compare>;
    using MapType = std::unordered_map<K,typename SetType::iterator>;

    SetType entries;
    Compare comp; // = "is-left-of"
    MapType references;
    long number_of_inserts;
public:
    PriorityQueue(Compare ordering)
    : entries(ordering), comp(ordering), number_of_inserts(0) {}

    using iterator = typename SetType::iterator;
    using const_iterator = typename SetType::const_iterator;

    iterator begin() { return entries.begin(); }
    iterator end()   { return entries.end(); }

    const_iterator begin() const { return entries.begin(); }
    const_iterator end()   const { return entries.end(); }

    bool is_before(iterator left, iterator right) const {
      if (left == right || left == entries.end()) return false;
      if (right == entries.end()) return true;
      return comp(*left, *right);
    }

    const std::pair<K,V>& front() const {
      return *(entries.begin());
    }
    const K& front_key() const {
      return front().first;
    }
    const V& front_value() const {
      return front().second;
    }
    const std::pair<K,V>& back() const {
      return *(entries.rbegin());
    }
    const K& back_key() const {
      return back().first;
    }
    const V& back_value() const {
      return back().second;
    }

    std::size_t size() {
      assert(entries.size()==references.size());
      return entries.size();
    }

    // for debugging:
    /*
    std::size_t entries_size() {
      return entries.size();
    }
    std::size_t references_size() {
      return references.size();
    }
    SetType& get_entries() {
      return entries;
    }
    MapType& get_references() {
      return references;
    }
    int test_key(const K& key) {
      typename MapType::iterator it = references.find(key);
      if (it == references.end()) return -1;
      return std::distance(entries.begin(), it->second);
    }
    int test_key_value(const std::pair<K,V>& key_value) {
      typename SetType::iterator it = entries.find(key_value);
      if (it == entries.end()) return -1;
      return std::distance(entries.begin(), it);
    }
    */


    std::pair<iterator,bool> push(const std::pair<K,V>& key_value) {
      // Keep a strict one-to-one mapping between a key and a queue entry.
      // Without this guard, duplicate keys can accumulate in `entries` while
      // `references` only tracks the last one, corrupting queue operations.
      /*
      typename MapType::iterator existing = references.find(key_value.first);
      if (existing != references.end()) {
        return std::make_pair(existing->second, false);
      }
      */

      std::pair<iterator,bool> res = entries.insert(key_value);
      if (res.second) {
        number_of_inserts++;
        references[key_value.first] = res.first;
      }
      return res;
    }
    std::pair<iterator,bool> push(const K& key, const V& value) {
      return push(std::make_pair(key,value));
    }

    const std::pair<K,V>& get(const K& key) const {
      typename MapType::const_iterator it = references.find(key);
      if (it == references.end()) throw std::runtime_error("Element not in queue");
      return *(it->second);
    }
    const              V& get_value(const K& key) const {
      return get(key).second;
    }

    iterator erase(const K& key) {
      typename MapType::iterator it = references.find(key);
      if (it == references.end()) return end();

      iterator entry = it->second;
      iterator next = entries.erase(entry);
      references.erase(it);

      return next;
    }
    iterator erase(iterator it) {
      if (it == entries.end()) return end();
      K key = (*it).first;

      references.erase(key);
      iterator next = entries.erase(it);

      return next;
    }

    const std::pair<K,V>& top() const {
      iterator it = entries.begin();
      if (it == entries.end()) throw std::runtime_error("Queue empty");
      return *it;
    }
    const              K& top_key() const {
      return top().first;
    }
    const              V& top_value() const {
      return top().second;
    }

    std::pair<K,V> pop() {
      std::pair<K,V> entry = top();
      erase(begin());
      return entry;
    }
    K              pop_key() {
      return pop().first;
    }
    V              pop_value() {
      return pop().second;
    }

    iterator       find(const K& key) {
      typename MapType::iterator it = references.find(key);
      if(it==references.end()) return entries.end();
      return it->second;
    }
    const_iterator find(const K& key) const {
      typename MapType::const_iterator it = references.find(key);
      if(it==references.end()) return entries.end();
      return it->second;
    }
    iterator       find(const std::pair<K,V>& key_value) {
      return (entries.find(key_value));
    }
    const_iterator find(const std::pair<K,V>& key_value) const {
      return (entries.find(key_value));
    }

    bool contains_key(const K& key) const {
      return (references.find(key)!=references.end());
    }
    bool contains(const std::pair<K,V>& key_value) const {
      return (entries.find(key_value)!=entries.end());
    }

    long inserts()
    {
      return number_of_inserts;
    }
};

namespace std {
    template<>
    struct hash<std::pair<int, int>> {
        std::size_t operator()(const std::pair<int, int>& p) const noexcept {
            return std::hash<int>()(p.first) ^ (std::hash<int>()(p.second) << 1);
        }
    };
}
/*
struct Qdata {
          int i;
          int j;
  mutable int old_r;
          int deg_lcm;
          int length;
          GpiList l_spoly; // maybe make vector?
          GpiList lcm;     // same
          long tie_break;
  mutable GpiList new_lead; // data needed to add reduction result as new GB element later
  mutable bool PC;
};
*/
struct Qdata {
  mutable int old_r;
          poly lcm;    
          poly l_spoly; 
          int deg_lcm;
          int deg_l_spoly;
          int ecart;
          int length;
          long insert_time;
  mutable GpiList new_lead; // data needed to add reduction result as new GB element later
  mutable bool PC;
};


// selection strategies: ////////////////////////////////////////////////////

/*
bool dp_length_larger_equal(
  std::pair<std::pair<int, int>, Qdata> const& left,
  std::pair<std::pair<int, int>, Qdata> const& right,
  long syz_comp);
  
  bool posInL110_larger_equal(GpiList& left, GpiList& right);
*/
  
/////////////////////////////////////////////////////////////////////////////



struct QueueOrdering {
  long syz_comp;
  //ring test;
  bool (*sel_strat_larger_equal)(std::pair<std::pair<int, int>, Qdata> const& left,
                                 std::pair<std::pair<int, int>, Qdata> const& right, long syz_comp);

  explicit QueueOrdering(long syz_comp, bool (*sel_strat_larger_equal)(std::pair<std::pair<int, int>, Qdata> const& left,
                                                                       std::pair<std::pair<int, int>, Qdata> const& right, long syz_comp))
  : syz_comp(syz_comp), sel_strat_larger_equal(sel_strat_larger_equal) {}

  bool operator()(
      std::pair<std::pair<int, int>, Qdata> const& left,
      std::pair<std::pair<int, int>, Qdata> const& right) const
  {
    return !sel_strat_larger_equal(left, right, syz_comp);
  }
};

//using sPairQueue_class = PriorityQueue<std::pair<int,int>,Qdata,QueueOrdering>;
class sPairQueue_class : public PriorityQueue<std::pair<int, int>, Qdata, QueueOrdering> {
private:
  long syz_comp;
public:
    explicit sPairQueue_class(long syz_comp, bool (*sel_strat_larger_equal)(std::pair<std::pair<int, int>, Qdata> const& left,
                                                                            std::pair<std::pair<int, int>, Qdata> const& right, long syz_comp))
  : PriorityQueue<std::pair<int, int>, Qdata, QueueOrdering>(QueueOrdering(syz_comp, sel_strat_larger_equal)), syz_comp(syz_comp) {}

  long get_syz_comp() const { return syz_comp; }

  iterator erase(std::pair<int, int> const& key);
  iterator erase(iterator entry);
};
// keys:    s-pair indices (i,j) where i<j (or i=j for initial generators)
// values:  struct of necessary information to sort s-pairs (degree, lead monomial, length, etc.)
// Compare: ordering of s-polnomials, should be the same as in Singular (has access to keys AND values)




bool strat_110_larger_equal(std::pair<std::pair<int, int>, Qdata> const& left, std::pair<std::pair<int, int>, Qdata> const& right, [[maybe_unused]] long syz_comp);
bool strat_15_larger_equal (std::pair<std::pair<int, int>, Qdata> const& left, std::pair<std::pair<int, int>, Qdata> const& right, [[maybe_unused]] long syz_comp);
bool strat_11_larger_equal (std::pair<std::pair<int, int>, Qdata> const& left, std::pair<std::pair<int, int>, Qdata> const& right, [[maybe_unused]] long syz_comp);
bool strat_0_larger_equal  (std::pair<std::pair<int, int>, Qdata> const& left, std::pair<std::pair<int, int>, Qdata> const& right, [[maybe_unused]] long syz_comp);



// PUT SOME OF THIS INTO THE .cpp! Also:
// "
// Using const& for the comparator arguments also avoids the current copies of Qdata and its lists on every comparison.
// "