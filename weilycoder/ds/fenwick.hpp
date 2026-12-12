#ifndef WEILYCODER_DS_FENWICK_HPP
#define WEILYCODER_DS_FENWICK_HPP
#include <vector>

template <typename it> constexpr it lsb(it x) { return x & -x; }

template <typename T = int, typename it = int> class point_add_range_sum {
  std::vector<T> d;

public:
  point_add_range_sum(const it n) : d(n) {}
  point_add_range_sum(const std::vector<T> &data) : d(data) {
    for (it i = 0; i < d.size(); ++i) {
      const it j = i + lsb(i + 1);
      if (j < d.size()) d[j] += d[i];
    }
  }

  it size() const { return d.size(); }

  void add(it i, const T &value) {
    for (; i < d.size(); i += lsb(i + 1)) d[i] += value;
  }

  T sum(it i) const {
    T result{};
    for (; i > 0; i -= lsb(i)) result += d[i - 1];
    return result;
  }

  T quary(it l, it r) const { return sum(r) - sum(l); }
};

template <typename T = int, typename it = int> class range_add_range_sum {
  std::vector<T> d1, d2;

  void add(it i, const T &value) {
    const T v1 = value * i;
    for (; i < d1.size(); i += lsb(i + 1)) d1[i] += value, d2[i] += v1;
  }

  static T sum(const std::vector<T> &d, it k) {
    T result{};
    for (; k; k -= lsb(k)) result += d[k - 1];
    return result;
  }

public:
  range_add_range_sum(const it n) : d1(n), d2(n) {}
  range_add_range_sum(const std::vector<T> &data) : d1(data.size()), d2(data.size()) {
    for (it i = 0; i < d1.size(); ++i) {
      d1[i] = data[i] - (i ? data[i - 1] : T{});
      d2[i] = d1[i] * i;
    }
    for (it i = 0; i < d1.size(); ++i) {
      const it j = i + lsb(i + 1);
      if (j < d1.size()) d1[j] += d1[i], d2[j] += d2[i];
    }
  }

  it size() const { return d1.size(); }

  void add(it l, it r, const T &value) { add(l, value), add(r, -value); }

  T sum(it l, it r) const { return (sum(d1, r) * r - sum(d1, l) * l) - (sum(d2, r) - sum(d2, l)); }
};

#endif // WEILYCODER_DS_FENWICK_HPP