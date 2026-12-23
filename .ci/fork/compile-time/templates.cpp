// Templates, concepts and overload resolution, without any header.
template <class T, T V> struct constant {
  static constexpr T value = V;
};
template <class T, class U> inline constexpr bool same = false;
template <class T> inline constexpr bool same<T, T> = true;
template <class T, class U>
concept same_as = same<T, U> && same<U, T>;
template <int I> struct tag : constant<int, I> {};
template <class... Ts> struct list {};

template <class T, class List> struct count_in;
template <class T, class... Ts>
struct count_in<T, list<Ts...>> : constant<int, (0 + ... + int(same<T, Ts>))> {
};

template <class T>
concept has_value = requires(T t) {
  { T::value } -> same_as<const int &>;
  t;
};
template <has_value T> constexpr int get(T) { return T::value; }
template <class T> constexpr int get(T) { return 0; }

template <class T, T... Is> struct sequence {};
template <int N> using make_sequence = __make_integer_seq<sequence, int, N>;

template <int I, int... Is> constexpr int row(sequence<int, Is...>) {
  return (0 + ... +
          (get(tag<(I * 64 + Is) % 1021>{}) +
           count_in<tag<Is>, list<tag<I>, tag<Is>, tag<Is + 1>>>::value));
}
template <int... Is> constexpr int table(sequence<int, Is...>) {
  return (0 + ... + row<Is>(make_sequence<64>{}));
}
int result = table(make_sequence<160>{});
