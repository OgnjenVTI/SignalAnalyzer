SIGNALANALYZER
===============

1. OPIS PROGRAMA

SignalAnalyzer je desktop aplikacija namenjena vizualizaciji i osnovnoj
obradi digitalnih mernih signala.

Program omogućava učitavanje podataka iz CSV datoteka, prikaz signala
u vremenskom domenu, rad sa više kanala i primenu osnovnih operacija
za obradu i analizu signala.


2. POKRETANJE PROGRAMA

Za pokretanje programa potrebno je pokrenuti datoteku:

    SignalAnalyzer.exe

Nije potrebna instalacija dodatnih biblioteka.


3. UČITAVANJE PODATAKA

Podaci se učitavaju pomoću opcije Load CSV u levom delu interfejsa.

Program očekuje CSV datoteku sledeće strukture:

    Time,Channel 1,Channel 2,Channel 3
    0.000,0.15,0.32,0.21
    0.001,0.18,0.35,0.24
    0.002,0.20,0.31,0.27

Prva kolona može sadržati vremenske vrednosti (Time) ili frekvencijske
vrednosti (Frequency). Ostale kolone predstavljaju pojedinačne merne
kanale.

Svaki red nakon zaglavlja predstavlja jedan uzorak signala.

Ukoliko CSV datoteka ne sadrži prvu kolonu označenu sa Time ili
Frequency, frekvencija odabiranja (Sample Rate) unosi se ručno
prilikom učitavanja podataka.


4. RAD SA KANALIMA

Nakon učitavanja CSV datoteke, dostupni kanali prikazuju se
u levom panelu aplikacije.

Izborom kanala korisnik određuje koji će signal biti prikazan
na grafiku.

Program podržava rad sa više kanala iz iste CSV datoteke.


5. OBRADA SIGNALA

Dostupne operacije obrade uključuju:

- Low-pass filter
- High-pass filter
- Band-pass filter
- Uklanjanje DC komponente (Remove DC)
- Normalizaciju signala

Filteri omogućavaju izdvajanje željenih frekvencijskih komponenti
signala. Normalizacijom se amplituda signala prilagođava zajedničkoj
referentnoj vrednosti.

Opcija Reset vraća signal na prvobitno učitane podatke.


6. FREKVENCIJSKA ANALIZA

Aplikacija omogućava analizu signala u frekvencijskom domenu
primenom brze Furijeove transformacije (FFT).

Rezultat se prikazuje u funkciji frekvencije, čime je omogućena
analiza frekvencijskih komponenti posmatranog signala.


7. IZVOZ PODATAKA

Aplikacija omogućava izvoz podataka u CSV formatu.

Prilikom izvoza korisnik može da odabere kanale koje želi da
sačuva, kao i da izveze samo prethodno izdvojeni segment signala.

Na ovaj način moguće je sačuvati obrađene podatke bez potrebe
za izvozom celokupnog skupa podataka.


8. TESTNI PODACI

U direktorijumu TestData nalaze se primeri CSV datoteka
koje se mogu koristiti za upoznavanje sa funkcionalnostima
programa i testiranje obrade signala.