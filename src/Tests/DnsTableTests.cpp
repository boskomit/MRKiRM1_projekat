#include "../DnsServer/DnsTable.h"
#include <cassert>
#include <sstream>
#include <iostream>

int main()
{
    DnsTable local, root;
    DnsTable::Address ip = 0;
    std::string error;
    std::istringstream first("# comment\n\nPortal.Test. 192.0.2.10 # local\n");
    std::istringstream second("mail.test 198.51.100.10\n");
    assert(local.Load(first, error) && local.Size() == 1);
    assert(root.Load(second, error));
    assert(local.Find("portal.test", ip) && ip == 0xC000020A);
    assert(!local.Find("mail.test", ip));
    assert(root.Find("mail.test", ip) && ip == 0xC633640A);
    assert(local.Store("mail.test", ip));
    assert(local.Find("MAIL.TEST.", ip) && ip == 0xC633640A);
    assert(local.Store("MAIL.TEST", 0));
    assert(local.Size() == 2 && local.Find("mail.test", ip) && ip == 0);
    assert(root.Find("mail.test", ip) && ip == 0xC633640A);
    assert(!local.Store("a..test", ip));

    for (auto row : { "bad.test 300.1.2.3", "bad.test", "bad.test 1.2.3.4 extra",
                      "NEW.test. 1.1.1.1", "-bad.test 1.2.3.4" })
    {
        std::istringstream invalid(std::string("new.test 1.2.3.4\n") + row);
        assert(!local.Load(invalid, error));
        assert(error.find("Line 2:") == 0);
        assert(!local.Find("new.test", ip) && local.Size() == 2);
    }
    std::cout << "DnsTable tests passed\n";
}
