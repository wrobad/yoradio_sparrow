# Obudowa Sparrow v01 (wersja ostateczna, 2026-12-26) = obudowa_0.3 z wydłużonymi bokami (+1,5 mm z przodu; bok_lewy/bok_prawy.stl), płaskim przodem i WAGO przewodami do góry

Wymiary jak w 0.2: **225 × 160 × 70 mm**. Układ przodu (2 ekrany Waveshare 19804, gałka x 193 z 35, dioda stand-by x 206 z 14), tył (USB-C, 2× RCA, wentylacja, uchwyty WAGO) i spód (podstawki ESP/DAC, wentylacja, nóżki) bez zmian, w tych samych miejscach co w 0.2.

## Co się zmieniło
- **Przód = jedna płyta 225 × 70** na całą szerokość i wysokość. Zasłania końce boków, spodu i pokrywy, więc patrząc od przodu nie widać żadnych styków. Krawędzie lica mają fazę 0,6 mm.
- Korpus jest cofnięty o 0,5 mm za krawędź przodu (boki x 0,5–224,5, spód od z 0,5, pokrywa do z 69,5). Daje to cienką linię cienia jak w gotowych urządzeniach i ukrywa niedokładności druku.
- **Lico przodu jest płaskie** (25.12). Wgłębione pole ekranów usunięte: przy druku licem do stołu wisiało 0,6 mm nad stołem. Czarne pole jak na wzorze można zrobić naklejką/folią albo cienką przyciemnianą plexi naklejoną na lico.
- **Boki** na pełną wysokość, każdy przykręcony 4 wkrętami z fazowanym łbem (widoczne tylko z boku, jak na wzorze): 2 do bloczków przodu, 2 do bloczków tyłu (y 10 i 150, z 9 i 61). Wkręty 2,9 mm lub M3 samogwintujące.
- **Pokrywa bez żadnych wkrętów i otworów na wierzchu**. Leży między bokami, wierzch równo z bokami. Pod spodem ma 4 bloczki (przy bokach, y 50 i 110); każdy bok wkręca się w nie 2 wkrętami z boku (z 61,5). Razem bok ma 6 wkrętów. (24.12: wcześniejszy klin w rowku Adam odrzucił jako luźny.) Przód pokrywy leży na półce przodu, tył na tylnej ściance. Przekrój: `podglad/przekroj_bok.png`.
- **Spód** między bokami, przykręcany od dołu jak dotąd (do boków, przodu i tyłu). Słupki pokrywy z 0.2 usunięte.

## Kolejność składania
1. Spód + przód + tył: wkręty od spodu.
2. Lewy bok: 4 wkręty z boku + 3 od spodu.
3. Elektronika, ekrany z listwami, gałka.
4. Pokrywa: kładziesz i przykręcasz 2 wkrętami przez lewy bok.
5. Prawy bok: 4 wkręty do przodu/tyłu, 2 do pokrywy, 3 od spodu.

## Do druku (wszystko płasko, licem do stołu, bez podpór)
przod, tyl, spod, pokrywa (wierzchem do stołu), bok_lewy, bok_prawy, dyfuzor, galka, listwa_boczna ×2, listwa_srodkowa. `probka_ekran.stl` = lewa część przodu z jednym ekranem do próby.

## Podgląd
`podglad/widok_3-4_lewo.png`, `widok_3-4_prawo.png`, `widok_przod.png`, `widok_bok.png`, `widok_tyl.png`, `rozlozona.png`, `przekroj_bok.png`.

## Do sprawdzenia
- Wkręty od spodu w bloczki boków przesunięte dalej od krawędzi (x 10 / 215, y 40 / 85 / 130), żeby fazowane otwory nie łamały krawędzi spodu.

## Próbka góry (2026-12-24, wersja z wkrętem)
`stl/probka_gora_bok.stl` (19,5 × 30, licem do stołu) + `stl/probka_gora_pokrywa.stl` (41 × 30, wierzchem do stołu, z bloczkiem): skręcasz jednym wkrętem 2,9 / M3 samogwintującym przez bok w bloczek.

## Uchwyty WAGO i gniazdo USB-C (zmiana 2026-12-25, Adam)
Wbudowane w `stl/tyl.stl`. Złączki 221-415 leżą poziomo (30 mm wzdłuż szerokości), **otworami na przewody do góry**, dźwigniami do środka obudowy; uchwyt otwarty od góry, złączkę wsuwasz z góry na wcisk. **Gniazdo USB-C przesunięte w lewo: środek x 104** (było 112,5, z 25 bez zmian), żeby po obu stronach zmieściły się uchwyty przed DAC: **lewy +5 V x 59,6–93, prawy GND x 115–148,5**, od z 6 do z 26,7. Podgląd: `podglad/uchwyty_wago.png`.
