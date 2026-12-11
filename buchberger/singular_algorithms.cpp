#include "singular_algorithms.hpp"

#include <Singular/libsingular.h>

#include <stdexcept>
//#include <iostream>
#include <unistd.h>
//#include <chrono>
#include <vector>

sPairQueue_class::iterator sPairQueue_class::erase(std::pair<int, int> const& key)
{
	return erase(find(key));
}

sPairQueue_class::iterator sPairQueue_class::erase(iterator entry)
{
	if (entry == end()) return end();

	poly lcm = entry->second.lcm;
	poly l_spoly = entry->second.l_spoly;
	iterator next = PriorityQueue<std::pair<int, int>, Qdata, QueueOrdering>::erase(entry);
	if (l_spoly != lcm) {p_Delete(&l_spoly, currRing);}
	p_Delete(&lcm, currRing);
	return next;
}


// selection strategies: ////////////////////////////////////////////////////

/*
//legacy selection strategy based on length and degree of lcm
bool dp_length_larger_equal(std::pair<std::pair<int, int>, Qdata> const& left,
                            std::pair<std::pair<int, int>, Qdata> const& right,
                            [[maybe_unused]] long syz_comp)
{
	GpiList const& left_lcm = left.second.lcm;
	GpiList const& right_lcm = right.second.lcm;
	int left_degree = left.second.deg_lcm;
	int right_degree = right.second.deg_lcm;
	int left_length = left.second.length;
	int right_length = right.second.length;

	GpiList::const_reverse_iterator left_it = left_lcm.rbegin();
	GpiList::const_reverse_iterator right_it = right_lcm.rbegin();
	int left_component = boost::get<int>(*left_it++);
	int right_component = boost::get<int>(*right_it++);

	if (left_lcm.size() != right_lcm.size()) {
		throw std::runtime_error("exponent vectors have different lengths (" +
				std::to_string(left_lcm.size()) + " and " +
				std::to_string(right_lcm.size()) + ") in dp_length_larger_equal");
	}
	if (left_degree != right_degree) { return left_degree > right_degree; }
	if (left_length != right_length) { return left_length > right_length; }

	for (; left_it != left_lcm.rend(); ++left_it, ++right_it) {
		int left_exponent = boost::get<int>(*left_it);
		int right_exponent = boost::get<int>(*right_it);
		if (left_exponent != right_exponent) {
			return left_exponent < right_exponent;
		}
	}
	if (left_component != right_component) {
		return left_component > right_component;
	}
	return left.second.tie_break >= right.second.tie_break;
}

bool posInL110_larger_equal(GpiList& left, GpiList& right)
{
	int left_degree = boost::get<int>(*std::next(left.begin(), 2));
	int right_degree = boost::get<int>(*std::next(right.begin(), 2));
	int left_length = boost::get<int>(*std::next(left.begin(), 3));
	int right_length = boost::get<int>(*std::next(right.begin(), 3));
	GpiList left_spoly = get_list(*std::next(left.begin(), 4));
	GpiList right_spoly = get_list(*std::next(right.begin(), 4));

	if (left_spoly.size() != right_spoly.size()) {
		throw std::runtime_error("exponent vectors have different lengths in posInL110_larger_equal");
	}

	GpiList::const_reverse_iterator left_it = left_spoly.rbegin();
	GpiList::const_reverse_iterator right_it = right_spoly.rbegin();
	int left_component = boost::get<int>(*left_it++);
	int right_component = boost::get<int>(*right_it++);

	if (right_component == -1) { return true; }
	if (left_component == -1) { return false; }
	if (left_degree != right_degree) { return left_degree > right_degree; }
	if (left_length > right_length) { return true; }

	for (; left_it != left_spoly.rend(); ++left_it, ++right_it) {
		int left_exponent = boost::get<int>(*left_it);
		int right_exponent = boost::get<int>(*right_it);
		if (left_exponent != right_exponent) {
			return left_exponent < right_exponent;
		}
	}
	return left_component >= right_component;
}
*/




bool strat_110_larger_equal(std::pair<std::pair<int, int>, Qdata> const& left, std::pair<std::pair<int, int>, Qdata> const& right, [[maybe_unused]] long syz_comp)
{
    if (left.second.deg_l_spoly != right.second.deg_l_spoly) {
        return left.second.deg_l_spoly >= right.second.deg_l_spoly;
    }
    
    if (left.second.length != right.second.length) {
        return left.second.length >= right.second.length;
    }

    int cmp = pLmCmp(left.second.l_spoly,right.second.l_spoly);
    if (cmp!=0) {
        return cmp > 0;
    }

	if (left.first.second != right.first.second) {
		return left.first.second > right.first.second;
	}
	return left.first.first >= right.first.first;
    //TIEBREAK return left.second.insert_time <= right.second.insert_time;
	/*
    if (left.first.second >= right.first.second) {
        return true;
    }
    return left.first.first <= right.first.first;
	*/
}

bool strat_15_larger_equal(std::pair<std::pair<int, int>, Qdata> const& left, std::pair<std::pair<int, int>, Qdata> const& right,[[maybe_unused]] long syz_comp)
{
    int left_sugar  = left.second.deg_l_spoly  + left.second.ecart;
    int right_sugar = right.second.deg_l_spoly + right.second.ecart;
    if (left_sugar != right_sugar) {
        return left_sugar >= right_sugar;
    }

    int cmp = pLmCmp(left.second.l_spoly,right.second.l_spoly);
    if (cmp!=0) {
        return cmp > 0;
    }

    if (left.first.second != right.first.second) {
		return left.first.second > right.first.second;
	}
	return left.first.first >= right.first.first;
    //TIEBREAK return left.second.insert_time <= right.second.insert_time;
	/*
	if (left.first.second >= right.first.second) {
        return true;
    }
    return left.first.first <= right.first.first;
	*/
}

bool strat_11_larger_equal(std::pair<std::pair<int, int>, Qdata> const& left, std::pair<std::pair<int, int>, Qdata> const& right, [[maybe_unused]] long syz_comp)
{
    if (left.second.deg_l_spoly != right.second.deg_l_spoly) {
        return left.second.deg_l_spoly >= right.second.deg_l_spoly;
    }

    int cmp = pLmCmp(left.second.l_spoly,right.second.l_spoly);
    if (cmp!=0) {
        return cmp > 0;
    }

    if (left.first.second != right.first.second) {
		return left.first.second > right.first.second;
	}
	return left.first.first >= right.first.first;
    //TIEBREAK return left.second.insert_time <= right.second.insert_time;
}

bool strat_0_larger_equal(std::pair<std::pair<int, int>, Qdata> const& left, std::pair<std::pair<int, int>, Qdata> const& right, [[maybe_unused]] long syz_comp)
{
    int cmp = pLmCmp(left.second.l_spoly,right.second.l_spoly);
    if (cmp!=0) {
        return cmp > 0;
    }

    if (left.first.second != right.first.second) {
		return left.first.second > right.first.second;
	}
	return left.first.first >= right.first.first;
    //TIEBREAK return left.second.insert_time >= right.second.insert_time;
}
/////////////////////////////////////////////////////////////////////////////


