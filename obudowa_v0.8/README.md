# Obudowa Sparrow v0.8 (2026-12-23), stara linia (wsuwana pokrywa)

Obudowa 0.1 (v0.7) z **nowym przodem pod ekrany IPS Waveshare Pico-ResTouch-LCD-2.8**. Boki, spód, tył, pokrywa, dyfuzor i gałka bez zmian (te same co w 0.1 / v0.7, nie trzeba ich drukować ponownie).

Ten sam przód (wyższy o 4 mm, bo pokrywa jest wsuwana) jest w nowej linii jako obudowa_0.2 (pokrywa bez śrub).

## Do druku
- `stl/przod.stl`: nowy przód.
- `stl/listwa_boczna.stl`: **2 sztuki** (lewa przy ekranie 1, ta sama obrócona jako prawa przy ekranie 2).
- `stl/listwa_srodkowa.stl`: 1 sztuka (między ekranami).
- `stl/uchwyt_wago.stl`: **2 sztuki**, uchwyty na złączki WAGO 221-415 (30 × 18,8 × 8,6), po jednej z każdej strony gniazda zasilania USB-C. Przyklejasz je od środka do tylnej ścianki: lewy (+5 V, czerwony) x 81–101,5, prawy (GND, czarny) x 123,5–144, od 2 mm nad dnem (z 6) do z 40, pod szczelinami. Złączki stoją pionowo spodem do ścianki, dźwigniami do środka, a otwory na przewody patrzą na zewnątrz, w stronę od gniazda. Podgląd: `uchwyt_wago_miejsce.png`.
- `stl/probka_ekran.stl`: lewa część przodu z jednym ekranem i słupkami do szybkiej próby.

## Mocowanie ekranów
Szkło ekranu zasłania całą płytkę razem z otworami, więc słupków od przodu nie da się zrobić.
- Szkło dolega do przodu w ramce, która je ustawia i nie przepuszcza światła (ścianka 1,2 mm, luz 0,3 mm).
- W rogi płytki wkręcasz mosiężne dystanse (koniec 17,2 mm od tyłu płytki, pomiar Adama).
- Na dystanse kładziesz listwy i przykręcasz je wkrętami M2,5 (otwory Ø2,9). Listwy biegną wzdłuż krótszych boków, omijają złącza 2×20 i kartę SD.
- Każdą listwę przykręcasz też do słupka w przodzie (Ø7, wkręt 2,9 / M3 samogwintujący, otwór w listwie Ø3,4). Słupki są 3: po lewej, między ekranami (wspólny) i po prawej.

## Wymiary (z modelu 3D Waveshare i pomiarów Adama)
- Płytka 70,2 × 52,2, szkło 69,2 × 50 (Adam: 52,1 i 49,7), od lica płytki do wierzchu szkła 3,7 mm.
- Otwory płytki: 4,0 mm od krótszych boków, 4,6 mm od dłuższych (górne to fasolki).
- Obraz 57,6 × 43,2 nie jest na środku płytki. Okno 62 × 47 jest wyśrodkowane na obrazie.
- Płytki: x 13,2–83,4 i 91,4–161,6, z 9,4–61,6 (środek z 35,5). Odstęp między obrazami ok. 20 mm (było 29).
- Lewy bloczek wkrętu przodu obniżony z 5,4 do 5,0 mm, żeby nie zahaczał o płytkę.

## Założenia do sprawdzenia
- **Góra ekranu**: karta SD u góry (jak na rysunku Waveshare), złącza po PRAWEJ patrząc od przodu. Na wewnętrznej stronie przodu są napisy „SD” i „ZŁĄCZA →”.
- **Dioda sygnalizacyjna 3 mm** pod gałką, z prawej (x 206, z 14), sterowana przez radio z wolnego pinu (Adam 23.12). Wciskasz ją od środka: otwór Ø3,1, kołnierz diody opiera się o tulejkę 1 mm, a czubek wychodzi ok. 0,3 mm przed lico. Opornik ok. 220 Ω.
- **Odbiornik podczerwieni**: na razie bez otworu i uchwytu (Adam 23.12: pilot później, z szybką z plexi będzie inny przód). Gotowy uchwyt pod płytkę HX1838 jest w skrypcie, włącza się przez IR_ON = True.
- Gwint dystansów przyjęty jako M2,5.

Współrzędne: x od lewej patrząc od przodu, y od przodu, z od dołu spodu.
