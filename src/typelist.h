#pragma once

#include "catch2/generators/catch_generators.hpp"

#include <type_traits>
#include <utility>

namespace ct::tl {

template <typename... Types>
struct TypeList {};

// Concat* Выживает первый
template <

    template <typename...> typename List1,
    template <typename...> typename List2,
    typename... Types1,
    typename... Types2>
List1<Types1..., Types2...> operator+(List1<Types1...>, List2<Types2...>);

template <typename... Lists>
using concat = decltype((Lists{} + ...));

/** Contains **/

template <typename Type, typename List>
struct contains_impl;

template <typename Type, typename... Types, template <typename...> typename List>
struct contains_impl<Type, List<Types...>> {
  static constexpr bool value = (std::is_same_v<Type, Types> || ...);
};

template <typename Type, typename List>
constexpr bool contains = contains_impl<Type, List>::value;

/** flip_all<List> **/

template <typename List>
struct flip_all_impl;

template <typename List>
using flip_all = typename flip_all_impl<List>::value;

template <typename List>
struct flip_one;

template <typename First, typename Second, template <typename...> typename List>
struct flip_one<List<First, Second>> {
  using value = List<Second, First>;
};

template <typename List>
using flip = typename flip_one<List>::value;

template <typename... Lists, template <typename...> typename List>
struct flip_all_impl<List<Lists...>> {
  using value = List<flip<Lists>...>;
};

/** index_of_unique<Type, List> **/

template <typename T, typename List>
struct index_of_unique_impl;

template <typename T, template <typename...> typename List, typename... Ts>
struct index_of_unique_impl<T, List<Ts...>> {
  static constexpr std::size_t compute() {
    std::size_t index = 0;
    auto check = [&index](bool match) -> bool {
      if (match) {
        return true;
      }
      ++index;
      return false;
    };
    (check(std::is_same_v<T, Ts>) || ...);
    return index;
  }

  static constexpr std::size_t value = compute();
};

template <typename T, typename List>
inline constexpr std::size_t index_of_unique = index_of_unique_impl<T, List>::value;

/** flatten<List> **/

template <typename List>
struct flatten_impl {
  using value = TypeList<List>;
};

template <typename List>
using flatten = typename flatten_impl<List>::value;

template <template <typename...> typename List, typename... Types>
struct flatten_impl<List<Types...>> {
  using value = concat<List<>, flatten<Types>...>;
};

/** merge_sort<List, Compare> **/

template <std::size_t VALUE>
struct index {
  static constexpr std::size_t value = VALUE;
};

template <typename List>
struct count_impl;

template <typename... Types, template <typename...> typename List>
struct count_impl<List<Types...>> {
  static constexpr std::size_t value = sizeof...(Types);
};

template <typename List>
inline constexpr std::size_t count = count_impl<List>::value;

template <typename List, typename Seq>
struct enumerate_impl;

template <typename... Types, std::size_t... INDICES, template <typename...> typename List>
struct enumerate_impl<List<Types...>, std::index_sequence<INDICES...>> {
  using value = List<List<index<INDICES>, Types>...>;
};

template <typename List>
using enumerate = enumerate_impl<List, std::make_index_sequence<count<List>>>::value;

template <typename... Types>
struct inherit : Types... {};

template <typename Map, typename Key>
struct map_find_impl;

template <typename... Lists, typename Key, template <typename...> typename List>
struct map_find_impl<List<Lists...>, Key> {
  template <typename... Other>
  static List<Key, Other...> f(List<Key, Other...>*);

  using derived = inherit<Lists...>;

  // derived* is implicitly convertible to List* for each List in Lists
  using value = decltype(f(static_cast<derived*>(nullptr)));
};

template <typename Map, typename Key>
using map_find = typename map_find_impl<Map, Key>::value;

template <typename List>
struct split_impl;

template <template <typename...> typename List, typename... Ts>
struct split_impl<List<Ts...>> {
private:
  using ourList = List<Ts...>;
  static constexpr std::size_t N = sizeof...(Ts);

  static constexpr std::size_t FirstCount = (N + 1) / 2;
  static constexpr std::size_t SecondCount = N / 2;

  using FirstIdxs = std::make_index_sequence<FirstCount>;
  using SecondIdxs = std::make_index_sequence<SecondCount>;

  using enumeratedList = enumerate<ourList>;

  template <typename Entry>
  struct get_value;

  template <std::size_t I, typename T, template <typename...> typename ListType>
  struct get_value<ListType<index<I>, T>> {
    using value = T;
  };

  template <std::size_t... Is>
  static List<typename get_value<map_find<enumeratedList, index<2 * Is>>>::value...>
      select_first(std::index_sequence<Is...>);

  template <std::size_t... Is>
  static List<typename get_value<map_find<enumeratedList, index<2 * Is + 1>>>::value...>
      select_second(std::index_sequence<Is...>);

public:
  using first = decltype(select_first(FirstIdxs{}));
  using second = decltype(select_second(SecondIdxs{}));
};

template <bool B>
struct conditional_impl;

template <>
struct conditional_impl<true> {
  template <typename T, typename F>
  using value = T;
};

template <>
struct conditional_impl<false> {
  template <typename T, typename F>
  using value = F;
};

template <bool B, typename T, typename F>
using conditional = typename conditional_impl<B>::template value<T, F>;

template <typename List1, typename List2, template <typename...> typename Compare, typename t = void>
struct merge_impl;

template <typename List1, typename List2, template <typename...> typename Compare>
using merge = typename merge_impl<List1, List2, Compare>::value;

template <
    template <typename...> typename List,
    template <typename...> typename Compare,
    typename Head1,
    typename Head2,
    typename... Rest1,
    typename... Rest2>
struct merge_impl<
    List<Head1, Rest1...>,
    List<Head2, Rest2...>,
    Compare,
    std::enable_if_t<Compare<Head1, Head2>::value>> {
  using value = concat<List<Head1>, merge<List<Rest1...>, List<Head2, Rest2...>, Compare>>;
};

template <
    template <typename...> typename List,
    template <typename...> typename Compare,
    typename Head1,
    typename Head2,
    typename... Rest1,
    typename... Rest2>
struct merge_impl<
    List<Head1, Rest1...>,
    List<Head2, Rest2...>,
    Compare,
    std::enable_if_t<!Compare<Head1, Head2>::value>> {
  using value = concat<List<Head2>, merge<List<Head1, Rest1...>, List<Rest2...>, Compare>>;
};

template <template <typename...> typename List, template <typename...> typename Compare>
struct merge_impl<List<>, List<>, Compare> {
  using value = List<>;
};

template <template <typename...> typename List, typename... Ts, template <typename...> typename Compare>
struct merge_impl<List<>, List<Ts...>, Compare> {
  using value = List<Ts...>;
};

template <template <typename...> typename List, typename... Ts, template <typename...> typename Compare>
struct merge_impl<List<Ts...>, List<>, Compare> {
  using value = List<Ts...>;
};

template <typename List, template <typename...> typename Compare>
struct merge_sort_impl;

template <typename List, template <typename...> typename Compare>
using merge_sort = typename merge_sort_impl<List, Compare>::value;

template <typename List, template <typename...> typename Compare>
struct merge_sort_impl {
  using first = typename split_impl<List>::first;
  using second = typename split_impl<List>::second;

  using sorted_first = merge_sort<first, Compare>;
  using sorted_second = merge_sort<second, Compare>;

  using value = merge<sorted_first, sorted_second, Compare>;
};

template <template <typename...> typename List, template <typename...> typename Compare>
struct merge_sort_impl<List<>, Compare> {
  using value = List<>;
};

template <template <typename...> typename List, typename T, template <typename...> typename Compare>
struct merge_sort_impl<List<T>, Compare> {
  using value = List<T>;
};

} // namespace ct::tl
