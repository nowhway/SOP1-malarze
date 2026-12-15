# SOP 1 - Symulator Malowania
| Etap 1 | Etap 2 | Etap 3 | Etap 4 |
| :-------------: |:-------------:|:-------------:|:-------------:|
| 4 pkt | 6 pkt     | 6 pkt      | 8 pkt     |
|\_ |\_ |\_ |\_|
 

## Specyfikacja
Celem jest utworzenie programu, który będzie uruchamiał instrukcje zawarte w dołączonych jako parametry plikach, które reprezentować będą *malarzy*; każdy taki plik składa się z następujących instrukcji:
  - MU / MD / ML / MR — przesuwa pędzel kolejno góra, dół, lewo, prawo.
  - P**color_id** — gdzie color_id to liczba całkowita kodująca kolor, zatem polecenie koloruje komórkę, na której postawiony jest pędzel.
  - **i**,**j** — polecenie znajdujące się na początku pliku, ustala pozycję początkową pędzla. 
  
  Przykładowa zawartość pliku:
  ```
  1,1
  P1
  MU
  P2
  MR
  P3
  ```
  ###### *zakładamy, że instrukcje są poprawne, nie należy nic sprawdzać pod kątem zgodności.*
Całe malowanie odbywać będzie się na płótnie (struktura **Canvas**), zestaw funkcji do jego manipulacji, inicjalizacji, jak i również funkcja służąca do odczytu instrukcji z plików *malarzy* *(oraz inne przydatne funkcje)* zostały już zdefiniowane i są dołączone przez nagłówek **utils.h**, oto krótkie streszczenie interfejsu:

- struktura **Brush**
```
int i,j — pozycja, na której znajduje się pędzel
int color_id — kod koloru
char* user — nazwa malarza (nazwa pliku)
```
- struktura **Canvas**
```
pixel pixels[PIXELS] — tablica pikseli na płótnie
```
- struktura **Pixel**
```
int paint_id — kod koloru
char* author — nazwa malarza
```

- ``void displayCanvas(canvas* c)`` — wyświetla płótno w jego obecnym stanie na terminal.
- ``pixel* getPixel(canvas* c, int i, int j)`` — zwraca wskaźnik na piksel na płótnie o pozycji (i,j).
- ``canvas* initCanvas()`` — zwraca wskaźnik na **dynamicznie** zaalokowaną pamięć, puste płótno.
- ``void setPixel(canvas* c, int i, int j, int p, char* a)`` — ustawia piksel na pozycji (i,j) na kolor o id **p** oraz autora piksela na **a**.
- ``char** loadLines(const char* path, int* count)`` — funkcja zwraca wskaźnik na tablicę **dynamicznie** zaalokowaną, gdzie każdy jej element to również **dynamicznie** zaalokowany napis będący instrukcją z pliku wskazywanego przez *path*, liczba elementów w tej tablicy zostanie zapisana do adresu pod *count*. Zwyczajnie lista instrukcji *malarza*, trzeba na końcu zwalniać pamięć!
- `void msleep(int ms)` — wstrzymuje wątek wywołujący na *ms* milisekund.
- `void cleanTerminal()` — czyści ekran terminala.
- stała `REFRESH_TIME` — określa czas opóźnienia w malowaniu w milisekundach.

## Zabronione jest korzystanie ze zmiennych globalnych oraz statycznych.





## Etap 1 (4 pkt) - stworzenie płótna i wykonanie pliku instrukcji
Użycie `./paint <painter>` uruchomi program z **jednym argumentem**, na którym program wykona następujące zadania:
- załadować instrukcje zawarte w podanym argumencie (użyj `loadLines(...)`).
  - `loadLines` musi zostać wywołane wewnątrz wątku malarza, co tyczy się również dalszych etapów!
- utworzyć płótno (`initCanvas()`)
- uruchomić malarza w oddzielnym wątku, dołącz go do wątku głównego, kiedy zakończy pracę (`pthread_join`).
- utworzyć strukturę **Brush**, a następnie uprzednio załadowane z *pliku* instrukcje wykonać przy pomocy tego obiektu zainicjalizowanego prawidłowymi danymi (uzupełnij pole *user* nazwą argumentu), działanie poleceń ma być zgodne ze specyfikacją, program kończy działanie bez błędów, z wyświetlonym prawidłowym obrazkiem (stosując `displayCanvas(canvas* c)`), wyświetlając pod nim `By: <autor>`

Pamiętaj, by wszelkie zasoby zwolnić.

> wskazówka: wydziel przetwarzanie komend do oddzielnej funkcji `processCommand(canvas* c, brush* b, char* command)`, kluczowy w zadaniu jest kod modularny, zalecane jest używanie `atoi`, `sscanf`, pamiętaj, że zakładasz, że komendy są prawidłowe! To diametralnie ułatwia zadanie.

Wykonaj `make all` oraz `make memePainter`, jeśli zobaczysz coś *cool*, to możesz uznać etap za zaliczony.

> ten etap jest prosty, do tej pory program powinien liczyć około **67** linijek.

## Etap 2 (6 pkt) - obsługa wielu malarzy
- Na tym etapie program będzie można uruchomić z wieloma argumentami: `./paint <malarz1> <malarz2> ...` Na każdego malarza będzie przypadał osobny *wątek*, który posiada swój własny **Brush**, wszyscy malują na płótnie jednocześnie.
- Do kodu przetwarzającego **(P)-aint** utworzonego w poprzednim etapie dołącz wywołanie `msleep(REFRESH_TIME * speed)`, gdzie współczynnik **speed** określa prędkość malarza i znajduje się w zakresie **[0.5, 1]**, mechanizm należy zaimplementować w sposób bezpieczny wątkowo (na przykład przy użyciu `rand_r`) — **UWAGA:** uśpienie wątku ma mieć miejsce podczas blokowania mutexa.
- Każdy piksel płótna powinien być chroniony za pośrednictwem mutexów, by uniemożliwić kilku malarzom dostęp do tego samego pola jednocześnie.
- Po zakończeniu pracy wszystkich malarzy wyświetl płótno oraz liczbę pikseli pochodzących od każdego autora:
```
<obrazek>
By: AutorA(<num of pixels>), AutorB(<num of pixels>), ...
```
> wskazówka: utwórz strukturę SharedMem, zaalokuj dla niej pamięć dynamicznie i przekazuj ją do wątków, stwórz na niej mutexy dla każdego piksela płótna.
- Obrazek dla tego etapu możesz uruchomić poleceniem `make awesomePainters`


## Etap 3 (6 pkt) - obsługa sygnałów

- Zaimplementuj system obsługi sygnałów **SIGINT** oraz **SIGALRM** przy pomocy dedykowanego wątku.
  - Jeśli program napotka sygnał **SIGINT**, ustawia w `SharedMem` flagę, na którą reagują wątki malarzy, wszystkie przestają malować na płótnie, wyświetlany jest przerwany stan obrazu w formacie identycznym jak poprzednio, dodatkowo dopisując wiadomość `> Painters have been brutally stopped ;C`, program posprząta wszystkie zasoby i zakończy działanie bez błędów.
  - W wątku sygnałowym wywołaj `alarm(1)` — komenda ta czeka sekundę i wysyła na proces **SIGALRM**, po odbiorze tego sygnału należy _czyścić ekran terminala_ oraz wypisywać obecny postęp malarzy (stosunek już wykonanych instrukcji do ich całkowitej ilości), po obsłudze sygnału wywołaj `alarm` znowu, tworząc cykl odświeżania postępu, przykładowa wiadomość (pokazuje się na czystym ekranie co sekunde):
```
> Malowanie w toku:
  MalarzA.txt [#####-----] 50%
  MalarzB.txt [###-------] 30%
  MalarzC.txt [#---------] 10%
> Malowanie możesz przerwać przy pomocy <C-C>
```

- Uruchom program tą samą komendą co w etapie drugim, użyj **Ctrl + C**, by wysłać **SIGINT**


## Etap 4 (8 pkt) - rozszerzenie reakcji na sygnały
- Rozszerz wątek obsługi sygnałów o **SIGUSR1** oraz **SIGUSR2**:
  - Jeśli program napotka **SIGUSR1**, na płótno zostanie wylana woda, każde pole zostaje wyczyszczone — jego kolor jest ustawiany na bazowy oraz NULL-owane jest pole autora, dla tej operacji należy zablokować wszystkie piksele na płótnie, po wyczyszczeniu płótna malarze kontynuują resztę pracy od miejsca, w którym przerwali.
  - Dla **SIGUSR2** program losuje jednego z aktywnych malarzy i anuluje go przy pomocy `pthread_cancel`, należy użyć mechanizmu *cleanup handler* — `pthread_cleanup_push` oraz `pthread_cleanup_pop`, odblokować wszystkie mutexy, zwolnić pamięć.
  - Przed wyświetlonym obrazkiem dodatkowo wypisz:
    - `> Water was spilled on the canvas while painters were painting!` jeśli użyto **SIGUSR1**
    - `> Painter X was cancelled at Y%` jeśli usunięto malarza, X to jego imię, Y to procent dotychczasowego progresu.
- Gdy wszyscy malarze zakończą pracę **LUB** zostaną anulowani, program czyści zasoby i wyświetla ten sam co wcześniej raport pod ostatecznym obrazkiem.
> **jak testować:** dla tego etapu uruchom `make cutePainters`, w oddzielnym terminalu (kiedy malarze malują) użyj kolejno komend: `pkill -USR1 -x paint` oraz `pkill -USR2 -x paint`. Komendy te wysyłają powyższe sygnały do procesu naszego programu.

# Kryteria Punktowania
- Program dla Etapu X
  - jeśli kod jest bezbłędny, program działa zgodnie ze specyfikacją, nie wyrzuca błędów, wypisuje odpowiednie wiadomości, otrzymuje **max punktów** za etap X
  - jeśli wypisywana jest nieprawidłowa wiadomość lub format jest niezgodny, odjęte zostaje **0.5 pkt**
  - jeśli **działa, lecz posiada niedociągnięcia bądź nie spełnia przypadków granicznych**, odjęte zostaje **1 lub 2 pkt**
  - jeśli kompletnie nie działa, lecz ze względu na trywialne błędy, można odjąć od **1 do 2 pkt**, a resztę punktów przydzielić
  - jeśli nie działa, a kod nie ma sensu, otrzymuje **0 pkt**
