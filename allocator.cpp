#include <iostream>
#include <vector>
#include <deque>
#include <list>

std::size_t cnt = 0;

template< typename T >
struct myAllocator {
	using value_type = T;
	using pointer = T*;
	using const_pointer = const T*;
	using void_pointer = void*;
	using const_void_pointer = const void*;
	using size_type = std::size_t;

	using is_always_equal = std::false_type;
	using propagate_on_container_copy_assignment = std::true_type;
	using propagate_on_container_move_assignment = std::true_type;
	using propagate_on_container_swap = std::true_type;

	std::size_t ID;

	myAllocator() : ID{ ++cnt } {
		std::cout << "myAllocator default constructor called, ID is " << ID << ", value_type is " << typeid(T).name() << "\n";
	};
	myAllocator(const myAllocator& other) : ID{ ++cnt } {
		std::cout << "myAllocator copy constructor called, new ID is " << ID << ", value_type is " << typeid(T).name() << "\n";
	}
	myAllocator& operator=(const myAllocator& other) {
		std::cout << "myAllocator copy assignment operator called, ID remains " << ID << "\n";
		return *this;
	}
	myAllocator(myAllocator&& other) noexcept : ID{ ++cnt } {
		std::cout << "myAllocator move constructor called, new ID is " << ID << ", value_type is " << typeid(T).name() << "\n";
	}
	myAllocator& operator=(myAllocator&& other) noexcept {
		std::cout << "myAllocator move assignment operator called, ID remains " << ID << "\n";
		return *this;
	}
	template<typename U>
	myAllocator(const myAllocator<U>& other) noexcept : ID{ ++cnt } {
		std::cout << "myAllocator templated copy constructor called, new ID is " << ID << ", value_type is " << typeid(T).name() << "\n";
	}
	~myAllocator() noexcept {
		std::cout << "myAllocator destructor called, ID was " << ID << "\n";
	}

	myAllocator::pointer allocate(std::size_t n) {
		if (n > max_size() || n == 0)
			throw std::bad_alloc();
		std::cout << "myAllocator::allocate called for [ " << n << " " << typeid(T).name() << "s ] by myAllocator ID [ " << ID << " ]\n";
		return static_cast<T*>(::operator new(n * sizeof(T)));
	}
	void deallocate(T* p, std::size_t n) {
		std::cout << "myAllocator::deallocate called for [ " << n << " " << typeid(T).name() << "s ] by myAllocator ID [ " << ID << " ]\n";
		::operator delete(p);
	}
	template<typename... Args>
	void construct(T* p, Args&&... args) {
		std::cout << "myAllocator::construct called for [ " << typeid(T).name() << " ] by myAllocator ID [ " << ID << " ]\n";
		::new (static_cast<void*>(p)) T(std::forward<Args>(args)...);
	}
	void destroy(T* p) {
		std::cout << "myAllocator::destroy called for [ " << typeid(T).name() << " ] by myAllocator ID [ " << ID << " ]\n";
		p->~T();
	}
	myAllocator::size_type max_size() const noexcept {
		return std::numeric_limits<size_type>::max() / sizeof(T);
	}
	template<typename U>
	bool operator==(const myAllocator<U>& other) const noexcept {
		//std::cout << "myAllocator::operator== called, result is [ " << ID << " == " << other.ID << " ] = " << ID == other.ID << "\n";
		return ID == other.ID;
	}
	template<typename U>
	bool operator!=(const myAllocator<U>& other) const noexcept {
		//std::cout << "myAllocator::operator!= called, result is [ " << ID << " != " << other.ID << " ] = " << ID != other.ID << "\n";
		// 로그를 남길 때는 operator!=에서 operator==를 호출하지 않도록 직접 비교
		return !(*this == other);
	}

	template<typename U>
	struct rebind {
		using other = myAllocator<U>;
	};
};

void banner(const char* title) {
	std::cout << "\n====================\n" << title << " ====================\n\n";
}

struct myType {
	int a;
	myType() : a(0) {
		std::cout << "myType default constructor called\n";
	}
	myType(const myType& other) : a(other.a) {
		std::cout << "myType copy constructor called\n";
	}
	myType& operator=(const myType& other) {
		std::cout << "myType copy assignment operator called\n";
		a = other.a;
		return *this;
	}
	myType(myType&& other) noexcept : a(std::move(other.a)) {
		std::cout << "myType move constructor called\n";
	}
	myType& operator=(myType&& other) noexcept {
		std::cout << "myType move assignment operator called\n";
		a = std::move(other.a);
		return *this;
	}
	~myType() {
		std::cout << "myType destructor called\n";
	}
};

int main() {
	{
		banner("A) vector push_back growth (reallocations)");
		using A = myAllocator<myType>;
		std::vector<myType, A> v{ A{} };

		for (int i = 0; i < 20; ++i) v.emplace_back();
	}

	// B) vector reserve
	{
		banner("B) vector reserve(100) then push_back 100");
		using A = myAllocator<myType>;
		std::vector<myType, A> v{ A{} };

		v.reserve(100);
		for (int i = 0; i < 100; ++i) v.emplace_back();
	}

	// C) vector resize
	{
		banner("C) vector resize(10) then resize(100)");
		using A = myAllocator<myType>;
		std::vector<myType, A> v{ A{} };

		v.resize(10);
		v.resize(100);
	}

	// D) shrink_to_fit (non-binding)
	{
		banner("D) vector reserve(1000), resize(10), shrink_to_fit()");
		using A = myAllocator<myType>;
		std::vector<myType, A> v{ A{} };

		v.reserve(1000);
		v.resize(10);
		v.shrink_to_fit();
	}

	// E) list node allocations (+rebind)
	{
		banner("E) list push_back 5 (node allocations + rebind)");
		using A = myAllocator<myType>;
		std::list<myType, A> lst{ A{} };

		for (int i = 0; i < 5; ++i) lst.emplace_back();
	}

	// F) deque block/map allocations (+rebind)
	{
		banner("F) deque push_back 200 (block/map allocations + rebind)");
		using A = myAllocator<myType>;
		std::deque<myType, A> dq{ A{} };

		for (int i = 0; i < 200; ++i) dq.emplace_back();
	}

	// G) move assignment behavior
	{
		banner("G) vector move assignment (observe allocator equality/propagation behavior)");
		using A = myAllocator<myType>;

		std::vector<myType, A> a{ A{} };
		std::cout << "=======================\n";
		std::vector<myType, A> b{ A{} };
		std::cout << "=======================\n";

		a.reserve(50);
		std::cout << "=======================\n";
		b.reserve(50);
		std::cout << "=======================\n";

		a.emplace_back();
		std::cout << "=======================\n";
		b.emplace_back();
		std::cout << "=======================\n";

		b = std::move(a);
		std::cout << "=======================\n";
	}

	// H) copy assignment behavior
	{
		banner("H) vector copy assignment (observe allocator equality/propagation behavior)");
		using A = myAllocator<myType>;

		std::vector<myType, A> a{ A{} };
		std::cout << "=======================\n";
		std::vector<myType, A> b{ A{} };
		std::cout << "=======================\n";

		a.reserve(50);
		std::cout << "=======================\n";
		b.reserve(50);
		std::cout << "=======================\n";

		a.emplace_back();
		std::cout << "=======================\n";
		b.emplace_back();
		std::cout << "=======================\n";

		b = a;
		std::cout << "=======================\n";
	}

	// I) swap behavior
	{
		banner("I) vector swap (observe allocator equality/propagation behavior)");
		using A = myAllocator<myType>;

		std::vector<myType, A> a{ A{} };
		std::cout << "=======================\n";
		std::vector<myType, A> b{ A{} };
		std::cout << "=======================\n";


		a.reserve(50);
		std::cout << "=======================\n";
		b.reserve(50);
		std::cout << "=======================\n";

		a.emplace_back();
		std::cout << "=======================\n";
		b.emplace_back();
		std::cout << "=======================\n";

		a.swap(b);
		std::cout << "=======================\n";
	}
}