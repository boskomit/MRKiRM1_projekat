# MRKiRM1 – simulacija DNS-a na dva nivoa

Projekat iz predmeta Međuračunarske komunikacije i računarske mreže 1.

**Faza 6** — Klijenti, lokalni server i korijenski server komuniciraju preko UDP-a na istom računaru. Koriste vlastiti format poruka za simulaciju DNS-a. Za upite koristi priloženi klijent.

## Pokretanje preko UDP-a

Otvori [DnsSimulation.sln](src/DnsSimulation.sln), izaberi **Debug | x86** (MSVC v145, Windows SDK 10.0) i pokreni **Build Solution**. Iz korijena repozitorijuma otvori tri PowerShell terminala i pokreni po jednu komandu u svakom, ovim redom.

| Terminal | Komanda | Uloga |
|---|---|---|
| 1 | `.\src\Debug\DnsServer.exe root` | Korijenski server na 127.0.0.1:5400 |
| 2 | `.\src\Debug\DnsServer.exe local` | Lokalni server na 127.0.0.1:5300 |
| 3 | `.\src\Debug\DnsClient.exe` | Interaktivni klijent na slobodnom portu |

Sačekaj da oba servera ispišu `Serving UDP`. Za više klijenata ponovi treću komandu u dodatnim terminalima. Komanda `exit` ili kraj standardnog ulaza zatvara proces. Server prijavljuje kod 2 za nepoznatu ili izostavljenu ulogu, 3 za grešku učitavanja, a 4 za grešku otvaranja UDP kanala. Greška `bind` sa kodom 10048 obično znači da je port već zauzet.

Za automatsku seriju upita dok serveri rade koristi jednu od komandi

```powershell
.\src\Debug\DnsClient.exe --auto
.\src\Debug\DnsClient.exe --auto portal.test mail.test mail.test unknown.test
```

U lokalnoj konzoli posmatraj ispise `Query`, `To root`, `Cached` i `Reply`. Prvi upit za `mail.test` poslije pokretanja lokalnog servera ide korijenu. Ponovljeni upit koristi keš. Ako sada ugasiš samo korijenski server, `mail.test` ostaje dostupan, a novi upit za `files.test` završava sa `Timeout` poslije približno dvije sekunde. Kada je lokalni server nedostupan, klijent čeka približno tri sekunde.

## Mrežne poruke i provjera

[DnsPacket](src/Common/DnsPacket.cpp) kodira oznaku `DS` (2 bajta), verziju 1 (1 bajt), rezultat (1 bajt), ID (4 bajta), IPv4 adresu (4 bajta) i ime (1–253 ASCII bajta bez završne nule). ID i IP adresa koriste mrežni redoslijed bajtova. Vrijednosti rezultata su 0 za upit, 1 za pronađenu adresu, 2 za nepoznato ime i 3 za istek vremena. Pošiljalac se određuje iz podataka koje vrati `recvfrom`.

Prijemna nit predaje datagrame automatu preko kernel poruka. Najviše 16 ulaznih datagrama može čekati obradu u kanalu. Višak se odbacuje. Lokalni server prati do 128 proslijeđenih upita i pri popunjenom kapacitetu vraća `Timeout` za dodatne upite koji zahtijevaju prosljeđivanje.

Za automatsku provjeru prvo zatvori ručno pokrenute servere i koristi početne tabele iz repozitorijuma. [UdpTests.ps1](src/Tests/UdpTests.ps1) pokreće i gasi vlastite procese. Testove konfiguracija pokreni redom jer koriste iste portove.

```powershell
.\src\Tests\UdpTests.ps1 Debug
.\src\Tests\UdpTests.ps1 Release
```

## Demonstracija servera bez mreže

```powershell
.\src\Debug\DnsServer.exe --demo
.\src\Tests\DnsServerTests.ps1 Debug
```

[ServerDemo](src/DnsServer/ServerDemo.cpp) pokreće oba automata i zadržava odgovore korijena dok lokalni server obrađuje nove upite. Potom ih isporučuje obrnutim redoslijedom. Oznaka `Forward` prikazuje ID dodijeljen prema korijenu. Oznaka `Client` prikazuje port klijenta i originalni ID.

Sa podrazumijevanim tabelama prvi upit za `mail.test` ide korijenu, a drugi dobija odgovor iz lokalnog keša. Oba upita za `unknown.test` idu korijenu. Za prvi `timeout.test` probni kanal podmeće pogrešan izvor, ime i ID. Lokalni server ih odbacuje i poslije približno dvije sekunde vraća `Timeout`. Zakašnjeli odgovor ne ulazi u keš.

Automatski test očekuje sadržaj tabela iz repozitorijuma. Za Release build zamijeni `Debug` sa `Release`. Argument `--demo` možeš unijeti i u **Project Properties → Debugging → Command Arguments** za DnsServer.

## Zasebna provjera klijenta

Opcija `--demo` koristi [DemoChannel](src/DnsClient/DemoChannel.cpp) sa unaprijed zadatim odgovorima.

```powershell
.\src\Debug\DnsClient.exe --demo --auto
.\src\Debug\DnsClient.exe --demo --auto portal.test mail.test unknown.test
.\src\Debug\DnsClient.exe --demo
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

- [UdpChannel](src/Common/UdpChannel.cpp) prima `StartChannel` i šalje `ChannelReady` protokolskom automatu. U mrežnom režimu pokreće nit za prijem datagrama.
- [DnsClient](src/DnsClient/DnsClient.cpp) zatim šalje `ClientReady` automatu [UserAuto](src/DnsClient/UserAuto.cpp).
- [DnsServer](src/DnsServer/DnsServer.cpp) koristi istu klasu za obje uloge. Uloga se bira pri pokretanju.
- [DnsMessages.h](src/Common/DnsMessages.h) definiše interne događaje i predviđene ishode upita. [DnsAutomate.cpp](src/Common/DnsAutomate.cpp) povezuje automate sa jezgrom.

## DNS tabele

Obje konfiguracije koriste [LocalDns.txt](src/Config/LocalDns.txt) i [RootDns.txt](src/Config/RootDns.txt). Putanja do direktorijuma `../Config` računa se od lokacije izvršnog fajla. Promjene važe pri sljedećem pokretanju bez ponovnog kompajliranja.

Svaki red sadrži ime i IPv4 adresu razdvojene razmakom ili tabulatorom, na primjer `portal.test 192.0.2.10`. Prazni redovi i tekst iza znaka `#` se zanemaruju. Imena koriste ASCII slova, cifre, crtice i tačke. `Portal.Test.` i `portal.test` predstavljaju isti ključ. Duplikat, neispravan zapis ili nedostupan fajl zaustavlja pokretanje uz izlazni kod 3.

[DnsTable](src/DnsServer/DnsTable.cpp) čuva adrese kao 32-bitne brojeve. Metoda `Store` dodaje ili ažurira zapis samo u memoriji. [Test](src/Tests/DnsTableTests.cpp) simulira prenos odgovora iz korijenske u lokalnu tabelu bez mreže.

## Testiranje

[DnsSimulation.sln](src/DnsSimulation.sln) sadrži projekte `DnsClient`, `DnsServer` i `DnsTests`. Za kompletan test izaberi **Build Solution** za obje konfiguracije (Debug i Release, x86). Zatvori ručno pokrenute servere kako bi portovi 5300 i 5400 bili slobodni. Skripte očekuju početne zapise u `src/Config`.

U korijenu repozitorijuma pokreni [RunTests.ps1](src/Tests/RunTests.ps1) pomoću PowerShella 7. Za jednu konfiguraciju zamijeni `All` sa `Debug` ili `Release`.

```powershell
pwsh -NoProfile -File .\src\Tests\RunTests.ps1 All
```

| Provjera | Šta se automatski provjerava |
|---|---|
| [DnsTests](src/Tests/DnsTests.cpp) | Učitavanje i izmjena tabela, format paketa, ispravna stanja klijenta i usmjeravanje poruka |
| [DnsClientTests](src/Tests/DnsClientTests.ps1) | Ručni i automatski unos, pogrešan ID i istek tajmera |
| [DnsServerTests](src/Tests/DnsServerTests.ps1) | Prosljeđivanje, obrnuti redoslijed odgovora, keširanje i zakašnjeli odgovor |
| [UdpTests](src/Tests/UdpTests.ps1) | Zasebni procesi, 12 klijenata, 128 aktivnih zahtjeva, prekoračenje kapaciteta, isticanje rokova, nedostupni serveri i ponovni start |

### Klijentski automat korak po korak

```powershell
.\src\Debug\DnsTests.exe --step
```

Testovi tabele i paketa najprije se izvršavaju automatski. Zatim svaki pritisak na Enter pokreće obradu jedne od sedam poruka kroz `Process()`. Dvije instance testnog automata `MessageFactory` zamjenjuju korisnika i kanal. Poslije pogrešnog ID-a klijent ostaje u `WaitingForReply`, a nakon ispravnog odgovora prelazi u `Ready`. Testni klijent ima rok od jednog sata radi pauza između koraka. U redovnom programu rok ostaje tri sekunde.

Bez opcije `--step` test se izvršava automatski. Neuspjela provjera prijavljuje grešku i vraća izlazni kod različit od nule, uključujući u Release konfiguraciji.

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
