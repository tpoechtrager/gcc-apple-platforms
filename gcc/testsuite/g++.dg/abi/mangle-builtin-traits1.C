// Built-in traits in signatures are mangled as by Clang.  The names are those
// of Clang 23.1.8.
// { dg-do compile { target c++23 } }

template<bool> struct B {};
template<class...> struct L {};
template<class T> struct W { using type = T; };
struct S { int x; };
struct X { using type = int; };
enum E { e };

template<class T> using U = __make_unsigned (T);
template<class T> U<T> f1 (T) { return 0; }
template<class T> void f2 (decltype (sizeof (__remove_pointer (T)))) {}
template<class T>
void f3 (__add_pointer (T), __add_pointer (T), T, T *,
	 __add_pointer (T *)) {}
template<class T>
void f4 (__underlying_type (T), T, __underlying_type (T)) {}
template<class T>
void f5 (__add_pointer (int), __add_pointer (T) *, const __add_pointer (T)) {}
template<class T> using RP = __remove_pointer (T);
template<class T>
void a1 (typename RP<T>::type, __remove_pointer (T)) {}
template<class T>
void a2 (const __remove_cv (T) &, __remove_cv (T), const __remove_cv (T) &) {}
template<class T>
void a3 (__remove_reference (T), __remove_reference (T)) {}
template<int I, class... T>
void p1 (__type_pack_element<I, T...> *, __type_pack_element<I, T...> *,
	 __type_pack_element<1, int, T...> *) {}
template<int I, class T>
void p2 (__type_pack_element<I + 1, int, T> *, T,
	 __type_pack_element<sizeof (T) - 4, T> *) {}
template<unsigned long I, class T>
void p3 (__type_pack_element<I, T, int> *) {}

template<class T> void g1 (B<__is_same (T, int)>, T, B<__is_same (T, int)>) {}
template<class T>
void g2 (B<__is_constructible (T, int, T *)>, B<__is_constructible (T)>) {}
template<class T> void g3 (B<__is_literal_type (T)>) {}
template<class T> auto g4 (T) -> B<__is_empty (T)> { return {}; }
template<class T> void g6 (__type_pack_element<0, T, int>) {}
template<class T> void g7 (B<__builtin_structured_binding_size (T) == 1>) {}
template<class... T>
void v1 (B<__is_constructible (int, T...)> *, T *...) {}
template<class T>
void v3 (B<__is_same (T *, const T *) && __is_empty (T)> *, T *, const T *) {}
template<class T> void v4 (decltype (B<__is_class (T)> ()) *) {}
template<class T> requires __is_class (T) void v5 (T) {}
template<class T>
void v6 (L<__decay (T), __add_lvalue_reference (T), __decay (T)> *) {}

void
h ()
{
  f1 (1L);
  f2<int *> (4);
  f3<int> (0, 0, 0, 0, 0);
  f4<E> (0, e, 0);
  f5<int> (0, 0, 0);
  a1<X *> (0, {});
  a2<int> (0, 0, 0);
  a3<int> (0, 0);
  auto x1 = &p1<0, int, long>;
  auto x2 = &p2<0, int>;
  auto x3 = &p3<0, int>;
  g1<int> ({}, 0, {});
  g2<int> ({}, {});
  g3<S> ({});
  g4 (S {});
  g6<int> (0);
  g7<S> ({});
  v1<int> (0, 0);
  v3<X> (0, 0, 0);
  v4<X> (0);
  v5 (X {});
  v6<int> (0);
}

// { dg-final { scan-assembler {\m_Z2a1IP1XEvNu16__remove_pointerIT_E4typeES3_\M} } }
// { dg-final { scan-assembler {\m_Z2a2IiEvRKu11__remove_cvIT_ES1_S3_\M} } }
// { dg-final { scan-assembler {\m_Z2a3IiEvu20__remove_reference_tIT_ES1_\M} } }
// { dg-final { scan-assembler {\m_Z2f1IlEu15__make_unsignedIT_ES0_\M} } }
// { dg-final { scan-assembler {\m_Z2f2IPiEvDTstu16__remove_pointerIT_EE\M} } }
// { dg-final { scan-assembler {\m_Z2f3IiEvu13__add_pointerIT_ES1_S0_PS0_u13__add_pointerIS2_E\M} } }
// { dg-final { scan-assembler {\m_Z2f4I1EEvu17__underlying_typeIT_ES1_S2_\M} } }
// { dg-final { scan-assembler {\m_Z2f5IiEvPiPu13__add_pointerIT_ES2_\M} } }
// { dg-final { scan-assembler {\m_Z2g1IiEv1BIXu9__is_sameT_iEEES1_S2_\M} } }
// { dg-final { scan-assembler {\m_Z2g2IiEv1BIXu18__is_constructibleT_iPS1_EEES0_IXu18__is_constructibleS1_EEE\M} } }
// { dg-final { scan-assembler {\m_Z2g3I1SEv1BIXu12__is_literalT_EEE\M} } }
// { dg-final { scan-assembler {\m_Z2g4I1SE1BIXu10__is_emptyT_EEES2_\M} } }
// { dg-final { scan-assembler {\m_Z2g6IiEv19__type_pack_elementILm0EJT_iEE\M} } }
// { dg-final { scan-assembler {\m_Z2g7I1SEv1BIXequ33__builtin_structured_binding_sizeT_ELi1EEE\M} } }
// { dg-final { scan-assembler {\m_Z2p1ILi0EJilEEvP19__type_pack_elementIXT_EJDpT0_EES4_PS0_ILm1EJiS2_EE\M} } }
// { dg-final { scan-assembler {\m_Z2p2ILi0EiEvP19__type_pack_elementIXplT_Li1EEJiT0_EES1_PS0_IXmistS1_Li4EEJS1_EE\M} } }
// { dg-final { scan-assembler {\m_Z2p3ILm0EiEvP19__type_pack_elementIXT_EJT0_iEE\M} } }
// { dg-final { scan-assembler {\m_Z2v1IJiEEvP1BIXu18__is_constructibleiDpT_EEEDpPS1_\M} } }
// { dg-final { scan-assembler {\m_Z2v3I1XEvP1BIXaau9__is_samePT_PKS2_Eu10__is_emptyS2_EEES3_S5_\M} } }
// { dg-final { scan-assembler {\m_Z2v4I1XEvPDTcv1BIXu10__is_classT_EEE_EE\M} } }
// { dg-final { scan-assembler {\m_Z2v5I1XQu10__is_classT_EEvS1_\M} } }
// { dg-final { scan-assembler {\m_Z2v6IiEvP1LIJu7__decayIT_Eu22__add_lvalue_referenceIS1_ES2_EE\M} } }
