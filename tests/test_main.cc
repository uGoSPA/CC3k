#include <string>
#include "test_framework.h"

int main(int argc, char *argv[]) {
    std::string filter = argc > 1 ? argv[1] : "";
    return cc3k_test::runAllTests(filter);
}
