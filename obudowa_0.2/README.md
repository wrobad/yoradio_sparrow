# Obudowa Sparrow 0.2 (2026-12-21, przód 2026-12-23), nowa linia

Pokrywa bez widocznych śrub: pełna płyta 225 × 160 leży na bokach, przodzie i tyle (jak spód), od spodu ma kołnierz i 4 słupki 10 × 10 przykręcane od dołu przez spód (otwory z fazą w spodzie przy x 9,2 / 215,8, y 55 / 105). Boki, przód i tył kończą się na 66 mm. Do tego **nowy przód pod ekrany IPS Waveshare Pico-ResTouch-LCD-2.8** i uchwytem na odbiornik IR. Dyfuzor i gałka jak w 0.1.

Ten sam przód jest w starej linii jako obudowa_v0.8 (wsuwana pokrywa). Tutaj jest niższy o 4 mm, bo pokrywa leży na wierzchu. Wszystko poniżej dotyczy obu wersji.

## Do druku
- `stl/przod.stl`: nowy przód (do całej obudowy 0.2 drukujesz też pokrywę, spód, boki i tył z tego folderu).
- `stl/listwa_boczna.stl`: **2 sztuki** (lewa przy ekranie 1, ta sama obrócona jako prawa przy ekranie 2).
- `stl/listwa_srodkowa.stl`: 1 sztuka (między ekranami).
- `stl/probka_ekran.stl`: lewa część przodu z jednym ekranem i słupkami do szybkiej próby.
- `stl/probka_ir.stl`: mały kawałek przodu z otworem i bloczkiem na płytkę odbiornika IR.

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
- **Odbiornik podczerwieni** HX1838 na płytce ok. 19,1 × 15,3 (ze zdjęcia Adama): otwór Ø5,5 z fazą od przodu pod gałką, z prawej (x 206, z 14). Płytka leży poziomo, elementami do góry, krawędzią z otworami dosunięta do przodu, przykręcona 2 wkrętami M2 do bloczka pod nią (otwory Ø1,8 co 11,1 mm). Założone: oś główki 2,8 mm nad płytką; sprawdź na `stl/probka_ir.stl`.
- Gwint dystansów przyjęty jako M2,5.

Współrzędne: x od lewej patrząc od przodu, y od przodu, z od dołu spodu.
