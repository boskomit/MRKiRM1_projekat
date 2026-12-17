# MRKiRM1 – simulacija DNS-a na dva nivoa

Projekat iz predmeta Međuračunarske komunikacije i računarske mreže 1.

**Faza 4** — Lokalna i korijenska instanca [DnsServer](src/DnsServer/DnsServer.cpp) obrađuju upite kroz FSM kernel. Demonstracija koristi tabele iz `src/Config` i simulira transport unutar jednog procesa. UDP soketi još nisu uključeni.

## Provjera oba servera

Otvori [DnsSimulation.sln](src/DnsSimulation.sln) i izaberi **Debug | x86** (MSVC v145, Windows SDK 10.0). Nakon **Build Solution** iz korijena repozitorijuma pokreni u PowerShellu

```powershell
.\src\Debug\DnsServer.exe --demo
.\src\Tests\DnsServerTests.ps1 Debug
```

[ServerDemo](src/DnsServer/ServerDemo.cpp) pokreće oba automata i zadržava odgovore korijena dok lokalni server obrađuje nove upite. Potom ih isporučuje obrnutim redoslijedom. Oznaka `Forward` prikazuje ID dodijeljen prema korijenu. Oznaka `Client` prikazuje port klijenta i originalni ID.

Sa podrazumijevanim tabelama prvi upit za `mail.test` ide korijenu, a drugi dobija odgovor iz lokalnog keša. Oba upita za `unknown.test` idu korijenu. Za prvi `timeout.test` probni kanal podmeće pogrešan izvor, ime i ID. Lokalni server ih odbacuje i poslije približno dvije sekunde vraća `Timeout`. Zakašnjeli odgovor ne ulazi u keš.

Automatski test očekuje sadržaj tabela iz repozitorijuma. Za Release build zamijeni `Debug` sa `Release`. Argument `--demo` možeš unijeti i u **Project Properties → Debugging → Command Arguments** za DnsServer.

## Zasebna provjera klijenta

Klijent i dalje koristi [DemoChannel](src/DnsClient/DemoChannel.cpp) sa unaprijed zadatim odgovorima.

```powershell
.\src\Debug\DnsClient.exe --auto
.\src\Debug\DnsClient.exe --auto portal.test mail.test unknown.test
.\src\Debug\DnsClient.exe
```

Bez argumenata klijent čita po jedno ime iz konzole do komande `exit` ili kraja ulaza. Opcija `--auto` izvršava zadatu listu ili četiri ugrađena primjera. Sljedeći upit se šalje nakon prethodnog rezultata. U Visual Studiju argumente unesi u **Project Properties → Debugging → Command Arguments**.

| Unos | Simulirano ponašanje |
|---|---|
| `portal.test`, `mail.test` | Adrese 192.0.2.10 i 198.51.100.10 |
| `timeout.test` | Izostaje odgovor, tajmer ističe nakon približno tri sekunde |
| `stale.test` | Odgovor s pogrešnim ID-om se odbacuje, zatim ističe tajmer |
| Drugo ispravno ime | `NameNotFound` |
| Neispravno ime | `Invalid name` bez slanja upita |

Klijentski primjeri rade bez pokrenutih servera i nezavisno od sadržaja konfiguracionih fajlova. Pokreni `.\src\Tests\DnsClientTests.ps1 Debug` ili `.\src\Tests\DnsClientTests.ps1 Release` poslije odgovarajućeg builda za provjeru oba režima.

Za odvojenu provjeru učitavanja tabela pokreni `.\src\Debug\DnsServer.exe local` i `.\src\Debug\DnsServer.exe root`. Server završava rad nakon inicijalizacije. Za nepoznatu ili izostavljenu ulogu vraća kod 2.

- [UdpChannel](src/Common/UdpChannel.cpp) prima `StartChannel` i šalje `ChannelReady` protokolskom automatu. U ovoj fazi spremnost se odnosi samo na rad unutar kernela.
- [DnsClient](src/DnsClient/DnsClient.cpp) zatim šalje `ClientReady` automatu [UserAuto](src/DnsClient/UserAuto.cpp).
- [DnsServer](src/DnsServer/DnsServer.cpp) koristi istu klasu za obje uloge. Uloga se bira pri pokretanju.
- [DnsMessages.h](src/Common/DnsMessages.h) definiše interne događaje i predviđene ishode upita. [DnsAutomate.cpp](src/Common/DnsAutomate.cpp) povezuje automate sa jezgrom.

## DNS tabele

Obje konfiguracije koriste [LocalDns.txt](src/Config/LocalDns.txt) i [RootDns.txt](src/Config/RootDns.txt). Putanja do direktorijuma `../Config` računa se od lokacije izvršnog fajla. Promjene važe pri sljedećem pokretanju bez ponovnog kompajliranja.

Svaki red sadrži ime i IPv4 adresu razdvojene razmakom ili tabulatorom, na primjer `portal.test 192.0.2.10`. Prazni redovi i tekst iza znaka `#` se zanemaruju. Imena koriste ASCII slova, cifre, crtice i tačke. `Portal.Test.` i `portal.test` predstavljaju isti ključ. Duplikat, neispravan zapis ili nedostupan fajl zaustavlja pokretanje uz izlazni kod 3.

[DnsTable](src/DnsServer/DnsTable.cpp) čuva adrese kao 32-bitne brojeve. Metoda `Store` dodaje ili ažurira zapis samo u memoriji. [Test](src/Tests/DnsTableTests.cpp) simulira prenos odgovora iz korijenske u lokalnu tabelu bez mreže.

Za pokretanje testa otvori Developer PowerShell for Visual Studio u korijenu repozitorijuma nakon Debug builda i izvrši

```powershell
Push-Location src/Debug
cl.exe /nologo /EHsc ../Tests/DnsTableTests.cpp ../DnsServer/DnsTable.cpp ws2_32.lib /Fe:DnsTableTests.exe
if ($LASTEXITCODE -eq 0) { .\DnsTableTests.exe }
Pop-Location
```

## Cilj simulacije

Prema [tekstu zadatka](docs/projekat.txt.txt), lokalni i korijenski server koriste isti tip automata. Svaki ima svoju početnu tabelu imena i 32-bitnih IP adresa, zadatu prije pokretanja sistema.

1. Klijent šalje ime lokalnom serveru.
2. Ako lokalni server zna adresu, odmah je vraća klijentu.
3. U suprotnom prosljeđuje upit korijenskom serveru. Dobijenu adresu upisuje u svoju tabelu i vraća klijentu. Sljedeći upit za isto ime može riješiti lokalno.

Server mora istovremeno opsluživati više klijenata. Jezgro upravlja promjenama stanja i na klijentskoj i na serverskoj strani.

## Struktura projekta

- [Klijent](src/DnsClient/main.cpp) pokreće klijentske automate. [Server](src/DnsServer/main.cpp) bira lokalnu ili korijensku ulogu prema argumentu komandne linije.
- [fsmSystem.cpp](src/kernel/fsmSystem.cpp) usmjerava poruke do instanci automata. [fsm.cpp](src/kernel/fsm.cpp) sadrži logiku obrade događaja u trenutnom stanju.
- [docs](docs/) sadrži zadatak, pravila izrade, priručnik jezgra i šablon izvještaja.

## Provjera ponašanja nakon implementacije

Provjeriti lokalni odgovor, prosljeđivanje korijenskom serveru i ponovljeni upit bez novog prosljeđivanja. Kod istovremenih upita provjeriti da svaki klijent dobije odgovor na svoje pitanje, čak i kada odgovori stignu drugim redoslijedom.
