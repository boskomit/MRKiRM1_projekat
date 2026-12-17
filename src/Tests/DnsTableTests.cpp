#include "../DnsServer/DnsTable.h"
#include "Check.h"
#include <sstream>
#include <iostream>

void TestTable()
{
    DnsTable local, root;
    DnsTable::Address ip = 0;
    std::string error;
    std::istringstream first("# comment\n\nPortal.Test. 192.0.2.10 # local\n");
    std::istringstream second("mail.test 198.51.100.10\n");
    Check(local.Load(first, error) && local.Size() == 1);
    Check(root.Load(second, error));
    Check(local.Find("portal.test", ip) && ip == 0xC000020A);
    Check(!local.Find("mail.test", ip));
    Check(root.Find("mail.test", ip) && ip == 0xC633640A);
    Check(local.Store("mail.test", ip));
    Check(local.Find("MAIL.TEST.", ip) && ip == 0xC633640A);
    Check(local.Store("MAIL.TEST", 0));
    Check(local.Size() == 2 && local.Find("mail.test", ip) && ip == 0);
    Check(root.Find("mail.test", ip) && ip == 0xC633640A);
    Check(!local.Store("a..test", ip));

    for (auto row : { "bad.test 300.1.2.3", "bad.test", "bad.test 1.2.3.4 extra",
                      "NEW.test. 1.1.1.1", "-bad.test 1.2.3.4" })
    {
        std::istringstream invalid(std::string("new.test 1.2.3.4\n") + row);
        Check(!local.Load(invalid, error));
        Check(error.find("Line 2:") == 0);
        Check(!local.Find("new.test", ip) && local.Size() == 2);
    }
    std::cout << "DnsTable tests passed\n";
}
