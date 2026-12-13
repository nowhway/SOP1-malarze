# SOP 1 - Symulator Malowania
| Etap 1 | Etap 2 | Etap 3 | Etap 4|
| :-------------: |:-------------:|:-------------:|:-------------:|
| 5 pkt | 5 pkt     | 7 pkt      | 7 pkt     |
|\_ |\_ |\_ |\_|
 

## Specyfikacja
Celem jest utworzenie programu który będzie uruchamiał instrukcje zawarte w dołączonych jako parametry plikach, które reprezentować będą *malarzy*,  każdy taki plik składa się z następujących instrukcji:
  - MU / MD / ML / MR — przesuwa pędzel kolejno góra, dół, lewo, prawo.
  - P**color_id**  — gdzie color_id to poprostu liczba całkowita kodująca kolor, zatem polecenie koloruje komórke na której postawiony jest pędzel.
  - **i**,**j** - polecenie znajdujące się na początku pliku, ustala pozycje początkową pędzla. 
  
  przykładowa zawartość pliku:
  ```
  1,1
  P1
  MU
  P2
  MR
  P3
  ```
  ###### *zakładamy że instrukcje są poprawne, nie należy nic sprawdzać pod kątem zgodności.*
Całe malowanie odbywać będzię się na płutnie, zestaw funkcji do jego manipulacją, inicjalizacją, jak i również funkcja służąca do odczytu instrukcji z plików *malarzy* zostały już zdefiniowane i są dołączone przez nagłówek **utils.h**, oto krótkie streszczenie interfejsu:

- ``void displayCanvas(canvas* c)`` — wyświetla płutno w jego obecnym stanie na terminal.
- ``pixel* getPixel(canvas* c, int i , int j)`` — zwraca wskaźnik na piksel na płutnie o pozycji (i,j)
- ``canvas* initCanvas()`` — zwraca wskaźnik na **dynamicznie** zaalokowaną pamięć, puste płutno.
- ``void setPixel(canvas* c, int i, int j, int p, char* a)`` — ustawia piksel na pozycji (i,j) na kolor o id **p**, oraz autora piksela na **a**.
- ``char** loadLines(const char* path, int* count)`` — funkcja zwraca wskaźnik na tablice **dynamicznie** zaalokowaną, gdzie każdy jej element to również **dynamicznie** zaalokowany napis będący intrukcją z pliku wskazywanego przez *path*, liczba elementów w tej tablicy zostanie zapisana do adresu pod *count*. Zwyczajnie lista instrukcji *malarza*, trzeba na końcu zwalniać pamięć!





## Etap 1 (4 pkt) - stworzenie płutna, i załadowanie pliku instrukcji
program zostanie uruchomiony poleceniem `./paint E1/instructionsE1.txt`, program ma wykonać kolejne zadania:
- załadować instrukcje zawarte w podanym pliku (użyj `loadLines(...)`).
- utworzyć puste płutno, oraz wyświetlić je na ekran przy pomocy komendy `displayCanvas(canvas* c)` .
- wypisać wszystkie instrukcje, w tej samej kolejności co w pliku. 
- zwolnić wszystkie zasoby.

## Etap 2 (4 pkt) - przetważanie instrukcji
program zostanie uruchomiony poleceniem `./paint E1/instructionsE1.txt`, ma on, utworzyć strukture **brush**,  a następnie uprzednio załadowane z `instructionsE1.txt` instrukcje, wykonać przy pomocy obiektu **brush**,  działanie poleceń ma być zgodne ze specyfikacją, program kończy działanie bez błędów, z prawidłowym obrazkiem i zwalniając wszelkie zasoby.

> wskazówka: wydziel przetważanie komend do oddzielnej funkcji `processCommand(canvas* c, brush* b, char* command)`, kluczowy w zadaniu jest kod modularny.
