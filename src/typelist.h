#include <type_traits>
#include <utility>

namespace ct::tl {
template <typename... Types>
struct TypeList {};

// Concat of two* Выживает первый
template <typename List1, typename List2>
struct concat2_impl;

template <
    template <typename...> typename List1,
    template <typename...> typename List2,
    typename... Types1,
    typename... Types2>
struct concat2_impl<List1<Types1...>, List2<Types2...>> {
  using type = List1<Types1..., Types2...>;
};

template <typename List1, typename List2>
using concat2 = typename concat2_impl<List1, List2>::type;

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

template <typename Type, typename List, std::size_t cur_index>
struct index_of_unique_impl;

template <typename Type, typename List>
constexpr std::size_t index_of_unique = index_of_unique_impl<Type, List, 0>::value;

template <typename First, typename... Rest, typename Type, template <typename...> typename List, std::size_t cur_index>
struct index_of_unique_impl<Type, List<First, Rest...>, cur_index> {
  static constexpr std::size_t value = index_of_unique_impl<Type, List<Rest...>, cur_index + 1>::value;
};

template <typename... Rest, typename Type, template <typename...> typename List, std::size_t cur_index>
struct index_of_unique_impl<Type, List<Type, Rest...>, cur_index> {
  static constexpr std::size_t value = cur_index;
};

/** flatten<List> **/

template <typename List>
struct flatten_impl;

template <typename List>
using flatten = typename flatten_impl<List>::value;

template <
    template <typename...> typename List,
    template <typename...> typename List2,
    typename... Types,
    typename... Rest>
struct flatten_impl<List<List2<Types...>, Rest...>> {
  using value = flatten<List<Types..., Rest...>>;
};

template <template <typename...> typename List, typename Head, typename... Rest>
struct flatten_impl<List<Head, Rest...>> { // первый элемент - не лист
  using value = concat2<List<Head>, flatten<List<Rest...>>>;
};

template <template <typename...> typename List>
struct flatten_impl<List<>> {
  using value = List<>;
};

/** merge_sort<List, Compare> **/

template <typename List>
struct split_impl;

template <template <typename...> typename List, typename First, typename Second, typename... Rest>
struct split_impl<List<First, Second, Rest...>> { // есть хотя бы два чувака
  using first = concat2<List<First>, typename split_impl<List<Rest...>>::first>;
  using second = concat2<List<Second>, typename split_impl<List<Rest...>>::second>;
};

template <template <typename...> typename List, typename... Rest>
struct split_impl<List<Rest...>> { // 0 или 1 чувак (добавим куда-то)
  using first = List<Rest...>;
  using second = List<>;
};

template <typename List1, typename List2, template <typename...> typename Compare>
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
struct merge_impl<List<Head1, Rest1...>, List<Head2, Rest2...>, Compare> {
  using value = std::conditional_t<
      Compare<Head1, Head2>::value,
      concat2<List<Head1>, merge<List<Rest1...>, List<Head2, Rest2...>, Compare>>,
      concat2<List<Head2>, merge<List<Head1, Rest1...>, List<Rest2...>, Compare>>>;
};

template <
    template <typename...> typename List1,
    template <typename...> typename List2,
    template <typename...> typename Compare,
    typename... Rest1,
    typename... Rest2>
struct merge_impl<List1<Rest1...>, List2<Rest2...>, Compare> {
  using value = concat2<List1<Rest1...>, List2<Rest2...>>;
};

template <typename List, template <typename...> typename Compare>
struct merge_sort_impl;

template <typename List, template <typename...> typename Compare>
using merge_sort = typename merge_sort_impl<List, Compare>::value;

template <template <typename...> typename List, template <typename...> typename Compare, typename... Types>
struct merge_sort_impl<List<Types...>, Compare> {
  using first = typename split_impl<List<Types...>>::first;
  using second = typename split_impl<List<Types...>>::second;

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
