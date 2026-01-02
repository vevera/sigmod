#include <chrono>
#include <thread>
#define SIGMOD_IMPLEMENTATION_
#define SIGMOD_DEBUG_

#include "sigmod.hpp"

#include <iostream>

void static_hi() { std::cout << "hi from static fn\n"; }

int main(int argc, char* argv[]) {
  class {
   public:
    void callback_from_class() {
      std::cout << "hellow from member fn of a class\n";
    }
  } a;

  // simple
  sigmod::signal say_hello;

  say_hello.connect([]() { std::cout << "hi from lambda\n"; });
  say_hello.connect(static_hi);
  say_hello.connect(a, &decltype(a)::callback_from_class);

  // intergers
  sigmod::signal<int, int> two_intergers;

  two_intergers.connect(
      [](int a, int b) { std::cout << "a + b : " << (a + b) << std::endl; });

  sigmod::ConnId multiply_conn = two_intergers.connect(
      [](int a, int b) { std::cout << "a * b: " << (a * b) << std::endl; });

  {
    struct {
      void bad_callback() { std::cout << "This thing is UB\n"; }
    } b;

    say_hello.connect(b, &decltype(b)::bad_callback);
  }

  std::this_thread::sleep_for(std::chrono::milliseconds(2000));

  say_hello.emit();
  two_intergers.emit(5, 3);

  two_intergers.disconnect(multiply_conn);

  two_intergers.emit(43, 3);

  return 0;
}
