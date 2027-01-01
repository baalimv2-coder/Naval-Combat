#include "naval/naval.hpp"

#include <cstring>

int main() {
  return std::strcmp(naval::version(), "0.1.0") == 0 ? 0 : 1;
}
