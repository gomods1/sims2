---
title: Handbok för Tillgänglighet för The Sims 2
lang: sv
toc-title: Innehåll
---

Tillgänglighet för The Sims 2 gör The Sims 2 Legacy Collection spelbart med en skärmläsare och bara tangentbordet. Modden läser upp varje skärm, dialogruta och panel genom din skärmläsare (NVDA, JAWS, Skärmläsaren och andra), låter dig röra dig genom dem med samma tangenter överallt och lägger till verktyg som en blind spelare behöver: en lista över tomtens föremål, en karta över tomten, en berättare för det spelet bara visar, platser där möbler får plats och en markör för att bygga.

Den här handboken öppnas med **Ctrl+Skift+F1** i spelet, på spelets språk. **Ctrl+F1** säger tangenterna på skärmen du är på.

## Kom igång

1. Kopiera `version.dll` och mappen `Sims2Access` till spelets mapp `EP9\TSBin` (den med `Sims2EP9.exe`), inuti `The Sims 2 Legacy Collection` i ditt Steam-bibliotek.
2. Starta din skärmläsare och starta sedan The Sims 2 Legacy Collection från Steam.
3. När spelfönstret öppnas hör du "Tillgänglighet för The Sims 2 laddad", och var hjälpen finns.

Modden talar spelets språk. För att byta det öppnar du Steam, sedan spelets Egenskaper, Allmänt, Språk. Modden talar engelska, franska, tyska, italienska, spanska, nederländska, danska, svenska, norska, finska, portugisiska, japanska, polska, förenklad och traditionell kinesiska, thai, koreanska, tjeckiska, ungerska och ryska.

Modden fungerar med den nuvarande Steam-versionen av spelet. Om spelet uppdateras och modden säger "spelversionen stöds inte", installera moddens nästa version.

## Röra sig: samma tangenter överallt

Varje skärm, dialogruta, panel och läge fungerar på samma sätt. Det du rör dig genom är en ring av **grupper** (en dialogrutas knappar, behoven, familjen, katalogen...). En grupp innehåller **objekt**, och vissa objekt öppnar en djupare **nivå**.

| Tangent | Vad den gör |
|---|---|
| Tabb, Skift+Tabb | Nästa eller föregående grupp. Gruppens namn och antal objekt sägs först. |
| Pil upp, Pil ned (eller Pil vänster, Pil höger) | Föregående eller nästa objekt i gruppen. I köp- och bygglägets kataloger bläddrar Pil vänster och Pil höger i stället sidan. |
| Home, End | Första eller sista objektet i gruppen. |
| Enter | Aktiverar objektet. På en nivå (en sort eller ett rum bland tomtens föremål): öppnar den. |
| Skift+Enter | Högerklicka på objektet som med spelets högra knapp: en önskan eller rädsla låses så att den stannar när dagen byts (dess hänglås), eller låses upp. |
| Backspace | En nivå tillbaka. |
| R | Säger objektet igen, med dess grupp. |
| Alt+bokstav | Nästa grupp vars namn börjar på den bokstaven. |
| Ctrl+F1 | Tangenterna på skärmen du är på. |
| Ctrl+Skift+F1 | Den här handboken. |

Kontroller säger vad de är efter sitt namn, som en skärmläsare gör: "Godkänn, knapp", "Alternativ, knapp, vald", "Blyg till Utåtriktad, skjutreglage, 6 av 10".

- **Skjutreglage** (personligheten i Skapa en sim): Pil vänster och Pil höger ändrar värdet och säger hur många poäng som är kvar. Home och End går till ändarna. På ansiktssidan i Skapa en sim och Skapa ett husdjur är varje finjustering ett reglage, som läses som neutralt eller plus eller minus av 100 (Skift med Pil vänster och Pil höger tar större steg); en färdig form säger hur mycket av den som används, och Pil vänster och Pil höger ändrar det också.
- **Textfält** (namn på familjer och simmar, fuskkonsolen): gå till fältet med pilarna och skriv: det får tangentbordet så snart fokus är på det. Varje bokstav upprepas, och Backspace säger vad den raderar. Pil vänster, Pil höger, Home och End flyttar i fältet och säger tecknet där; Delete säger tecknet den tar bort.
- **Skrivskyddade objekt** som spelet förklarar när musen hålls över dem (en färdighet, ett intresse, ett yrkesområde): Enter läser upp förklaringen.
- **Inaktiverade kontroller** säger "inte tillgänglig" och aktiveras inte.

Huvudskärmens sista grupp är **modhjälp**: dess knappar säger tangenterna på den skärmen (som Ctrl+F1) och öppnar den här handboken (som Ctrl+Skift+F1).

## Läsa mer: granskningsbuffertarna

Allt får inte plats på en talad rad. Modden har två buffertar som du kan läsa rad för rad:

- **detaljer**: allt om det som just sades: en produkts beskrivning, en kontrolls verktygstips, en plats ruta och riktning, ett föremåls pris och dess plats i gruppen ("3 av 12").
- **händelser**: det som har hänt: köp, försäljningar, texter från dialogrutor, allt berättaren har sagt.

| Tangent | Vad den gör |
|---|---|
| Ctrl+Pil upp | Nästa rad, djupare in i bufferten. |
| Ctrl+Pil ned | Tillbaka mot toppen. |
| Ctrl+Pil vänster, Ctrl+Pil höger | Växlar mellan buffertarna. |

## Grannskapet

Grannskapets första grupp är **tomter**: varje tomt säger sitt namn, sin sort, vem som bor där (lägenheter med sina hyresgäster) och sin storlek ("40 gånger 30 rutor"). Enter på en tomt öppnar spelets tomtpanel.

För att flytta in en familj väljer du familjen i familjekorgen (panelen Familjer) och trycker sedan Enter på en tomt: spelet frågar om de ska flytta in och vad det kostar.

När flera familjer bor i samma lägenhetshus listar Enter på huset dem, med medlemmar och pengar; Backspace går tillbaka till tomterna. Enter på en familj spelar den: modden väljer dess lägenhet i spelets panel och går in på tomten. Om det inte går förblir panelen öppen: välj familjen där och sedan Öppna tomt.

För att flytta ut en familj, tryck på flyttknappen i panelen Familjer, sedan Enter på familjens tomt eller på familjen i en byggnads lista. Spelet ber om bekräftelse, och du svarar.

## Skapa en familj och simmar

Skapa en familj, Skapa en sim och Skapa ett husdjur är grupper som vilken skärm som helst:

- Skriv familjenamnet och varje sims namn i deras textfält.
- Ålder, kön, hy, kropp och rutnäten med huvuden, frisyrer, kläder, smink och tillbehör ("3 av 6";
  husdjursraser med namn). Varje miniatyr beskrivs: ett huvud genom färgen på hår, ögon och hy
  ("Svart hår, Ögonfärg: Brunt, Hudfärg: mörk, 2 av 12"), frisyrer, kläder och resten genom stil
  först och färgen för sig ("cornrows, långt, Rött hår", "tjock, färg: svart", "t-shirt, korta ärmar, färg: grå"). Orden kommer från
  spelets egna namn på dem, så några få har bara en färg eller ingenting.
  Hudproverna säger sin ton ("Hudfärg: ljus"). De två kroppsformerna i steg 1 heter "Kroppstyp: smal" och "Kroppstyp: kraftig". En vald knapp sägs bara "vald".
- **Ansiktssidan**: varje del (ögonbryn, ögon, näsa, mun, käke, hela ansiktet) har en grupp färdiga former, som skiljs åt med sitt nummer, och en grupp finjusteringar, var och en med ett namn ("näsbredd", "ögon, högre eller lägre") och med sin vänstra och högra ände.
- **Ctrl+Skift+E** säger alla val som gjorts hittills för den sim eller det husdjur som skapas. Efter varje val sägs den valda delen en stund senare hel, med färg och form tillsammans (hårfärgen med frisyren, ögonfärgen med ögonens form).
- **Hårsidan** har tre separata grupper: hårfärg (svart, brun, blond, röd, anpassad), frisyrer (rutnätet; varje frisyr beskrivs och dess färg sägs sist) och outfits (outfitflikarna och knappen som ställer in håret för varje outfit).
- **Steg**: att gå till ett annat steg i Skapa en sim säger först dess namn ("Steg 3: Hår & ansikte").
- **Rutnät**: Upp och Ned går miniatyr för miniatyr, Pil vänster och Pil höger bläddrar rutnätets sida ("sida 2 av 5" och den första miniatyren på den nya sidan). Tabb in i en grupp landar på det som är valt där.
- **Ctrl+F** hittar ett val som visas med ord: skriv en färg eller en stil ("röd", "lockigt"), pilarna går genom träffarna, Enter väljer, Escape går tillbaka. Bara sidan som visas söks igenom.
- **Godkänn sim** varnar en gång när förnamnet är tomt eller personlighetspoäng återstår; Enter igen avslutar ändå.
- **Skapa ett husdjur** fungerar likadant. Päls, färger, teckningar, pälstillbehör och halsband beskrivs efter sina namn ("burrig päls, tigrerad", "pudelklippning, vit"), de färdiga formerna efter sin typ ("hängöron, spårhundstyp") och varje justering efter vad den gör ("längre nos", "hängande läppar"). En teckning säger var den sitter ("socka, fram vänster", "rygg, mjuk kant, stor storlek"), ett halsband sitt mönster och sin färg ("botten, färg: svart"), öronen och svansarna sin form ("svans ringlad över ryggen"). På pälssidan utgör lagren en egen grupp: Enter på ett lager väljer det, sedan ändrar färg- och teckningsrutnäten det lagret, och lagrets opacitet är ett skjutreglage (Pil vänster och Pil höger).
- **Personlighet**: Pil vänster och Pil höger lägger till eller tar bort ett poäng från varje par av egenskaper ("6 av 10, 4 poäng kvar").
- Ambition, stjärntecken och preferenser är knappar. Varje stjärntecken lägger sin beskrivning i detaljbufferten, med de tecken det kommer överens med och de det inte kommer överens med. Varje ruta säger om den hör till "Tändande" eller "Avtändande", sedan egenskapen i den, eller "tomt".
- **Familjeträdet** (Familjerelationer): Enter på en sim plockar upp den, Enter på en annan sim förenar dem (spelet frågar sedan hur de är släkt), Enter på samma sim lägger ner den igen.

## Tomten: Boendeläge

På en tomt är skärmen en ring av grupper som vilken annan som helst. Tabb går genom dem i den här ordningen:

1. **behov** för den valda simmen, vart och ett med sin nivå och, medan det rör sig, spelets pilar: "Hunger, 40 procent, stiger snabbt".
2. **åtgärdskö**: vad den valda simmen ska göra; Enter avbryter en handling.
3. **föremål efter sort** och **föremål efter rum**: tomtens föremål (se nedan).
4. Spelets paneler: kontrollpanelen, Sim-panelen (behov, relationer, jobb, färdigheter, personlighet, intressen...), familjen, önskningar och rädslor, och varje panel du öppnar.
5. **modhjälp**.

Sim-panelen säger simmens ambition ("Ambition: 24 procent"). Med universitetsexpansionen (University) säger inflytelsemätaren namnet som spelet ger simmens inflytande och hur full den är ("Inflytelsemätaren: Övertygande övertalare, 40 procent"); med hobbyexpansionen (FreeTime) säger den livslånga ambitionsmätaren sin nivå och hur full den är. Enter på någon av dem lägger spelets beskrivning i detaljbufferten. Ambitionsknappen nämner också den sekundära ambitionen (FreeTime); dess önskningar och rädslor finns i samma listor som den förstas. Belöningspanelen (Belöningar, sedan Ambitionsbelöningar) säger ambitionspoängen du kan spendera, och varje belöning sitt namn, sitt pris i ambitionspoäng och om simmen har råd ("har inte råd"); beskrivningen finns i detaljbufferten.

Ambitionsmätaren säger också sin färg, spelets ambitionsnivå: platina, guld, mörkgrön, ljusgrön, röd, eller "röd, nära att misslyckas" när simmen är nära ett ambitionsmisslyckande. Skift+Enter på en önskan eller rädsla i panelen för önskningar och rädslor låser den, som spelets högerklick (spelet visar ett hänglås): den stannar när dagen byts tills den uppfylls; Skift+Enter igen låser upp den. En låst önskan säger "låst".

Humörmätaren i behovspanelen säger hur simmen mår: bra, neutralt eller dåligt, med hur full den är ("70 procent, bra"). Enter på ambitionsmätaren lägger i detaljbufferten det spelet visar när man pekar på den: namnet på simmens ambitionsnivå, livsönskan med sin beskrivning och vad mätaren är till för. Detaljerna för den livslånga ambitionsmätaren börjar också med livsönskan.

Karriärsbelöningar säger sin karriär och om simmen har låst upp dem ("Kirurgdocka, karriär: Medicin, låst"). Med hobbyexpansionen (FreeTime) öppnar knappen Livslånga ambitionsbonusar förmånerna: var och en säger sitt namn och om den är ägd, vald eller låst, med beskrivningen i detaljbufferten; Enter väljer den eller tar bort den, och Acceptera köper det valda. Sidan Katalog listar vad simmen bär på ("Mobiltelefon, 2"); Enter tar fram det för att placera det på tomten, med samma tangenter som vid placering i köpläget. När en sim tar rester ur kylskåpet säger varje rätt i spelets "Välj en rätt" vad som finns på den ("Serveringsskål: Chili con carne").

Sidan Relationer säger för varje person den dagliga och den livslånga relationen och sedan ikonerna som spelet visar: vän, bästa vän, bästisar för evigt, förälskelse, kärlek, kilar stadigt, förlovad, gift, ovän, familj, personkemin, och för husdjur deras kön och husdjursrelationerna (herre, flock, min, djurkompis).

Sidan Minnen säger efter varje minnes namn om det är ett "gott minne" eller ett "dåligt minne", vilket spelet visar med en grön eller röd bakgrund.

Sidan Personkemi (Nattliv) säger varje egenskap med sin rubrik, "Tändande" eller "Avtändande". Ett husdjurs sida Djurologi säger varje par egenskaper som djuret har det: en av de två eller ingen av dem ("varken Hyper eller Lat"). Spelet ger inte dessa par något tal.

Spelets alternativ (knappen Alternativ på kontrollpanelen) läses på samma sätt: varje val säger sin inställning ("Skuggor: Hög") och skjutreglagen, som musikens volym, ändras med Pil vänster och Pil höger ("Musik, skjutreglage, 35 av 100"). En radiostations låtar är en egen grupp; Enter slår på eller av en låt.

Jobbsidan säger simmens arbetstider; Enter på dem lägger till när samåkningen kommer. För att säga upp ett jobb, ring till jobbet på telefonen. Varje färdighet säger sin nivå och, när nästa befordran kräver mer, hur mycket: "Matlagning, 2 av 10, nästa befordran kräver 4". Prestationsstapeln säger hur full den är ("Arbetsprestation, 87 procent"), och familjevännerna hur många simmen har och hur många till som behövs för nästa befordran ("Familjevänner: 4, 1 till behövs för nästa befordran").

Personligheten på sidan Simologi säger varje par av egenskaper med sitt värde; Enter på ett par säger beskrivningen av varje egenskap, den vänstra först. Rykte (Lägenhetsliv) säger simmens rykte med spelets ord ("Rykte: Hedervärd hyresgäst"), och Enter förklarar det. Enter på Simbiografi läser simmens biografi.

### Välja simmar och kameran

| Tangent | Vad den gör |
|---|---|
| Ctrl+1 till Ctrl+9 | Väljer familjens första till nionde sim. |
| Ctrl+E | Den valda simmen på en rad: var, vad den gör, akuta behov. Även om simmen fryser eller är för varm. |
| Ctrl+Skift+E | Hur en Sim ser ut: ålder, hår, hud, ögon, glasögon, kropp och kläder, med spelets ord. Den Sim som har fokus bland tomtens saker, annars den valda; i Skapa en sim den sim som skapas. En Sims detaljer (Ctrl+Pil upp på den) säger det också. |
| Ctrl+Skift+A | Vad en Sims kropp gör nu, beskrivet utifrån de animationer spelet spelar upp: vilorörelser, reaktioner och sätt att göra saker som ger spelet dess charm. Den Sim som har fokus bland tomtens saker, annars den valda. |
| Ctrl+T | Säger varje ny timme på klockan ("klockan är 14:00"), eller slutar. Användbart på högsta hastighet. |
| Ctrl+Skift+F | Kameran följer den valda simmen, eller förblir fri. |

Kameran följer den valda simmen, eftersom spelets ljud kommer från det som syns på skärmen. När fokus visas på skärmen (Ctrl+Skift+V) glider kameran till varje sak du bläddrar till i stället för att hoppa.

Zoomen och kamerans riktning sägs när de ändras (Z och X zoomar), och kontrollpanelen har dem också: "kamera: nära, 5 av 6, mot nordost". Riktningen är dit skärmens överkant tittar.

### Tomtens föremål

Allt på tomten finns i två grupper: **föremål efter sort** (simmar, sedan köplägets kategorier: komfort, ytor, apparater..., sedan övrigt) och **föremål efter rum** (den valda simmens rum först, sedan de andra, vart och ett med sin våning). Möbler över flera rutor (sängar, soffor, bord) räknas en gång. Enter på en sort eller ett rum listar dess föremål, de närmaste först, som "Kylskåp, kök, 6 rutor åt nordost" från den valda simmen. Backspace går tillbaka till sorterna eller rummen. Rummens namn är moddens gissning utifrån vad som finns i dem.

Rum med samma namn säger vilken sida av tomten de ligger på: "Badrum (öster)", "Badrum (väster)".

Du behöver inte gå dit med Tabb: Page-tangenterna bläddrar genom föremålen var som helst på tomten, i boende-, köp- och byggläge.

| Tangent | Vad den gör |
|---|---|
| Page Down, Page Up | Nästa eller föregående föremål av den sort eller i det rum som valdes senast. |
| Skift+Page Down, Skift+Page Up | Nästa eller föregående sort av föremål. |
| Ctrl+Page Down, Ctrl+Page Up | Nästa eller föregående rum (första trycket: den valda simmens rum). |
| Enter | Föremålets interaktioner (i köpläge: plockar upp det för att flytta det). |
| Ctrl+Enter | Skickar den valda simmen till föremålet. |
| Ctrl+Skift+Enter | Spring dit. |
| Ctrl+F | Hitta en sak: skriv en del av namnet ("tel" hittar telefonen, accenter spelar ingen roll). Upp och Ned går genom träffarna, Enter agerar på den, Ctrl+Enter går dit, Delete tar bort en dörr eller ett fönster, Escape går tillbaka dit du var. |
| Delete | På en dörr eller ett fönster, i köpläge eller med byggläges hand: plockar upp den och säljer den med återbetalning. |

Simmar med ett jobb på tomten säger det: "Ravi Pérez, brevbärare", servitören, kocken, trädgårdsmästaren, hembiträdet. Ett husdjurs matskål säger om det finns mat i den. Taxin och andra bilar vid trottoarkanten, bland dem bilen som hämtar en sim för en utflykt, finns bland övrigt medan de väntar.

Efter simmarna kommer **problem**: det som kräver uppmärksamhet, som trasiga saker, saker som behöver städas, en tom matskål, pölar, skräp, aska och eld. Sist kommer **dörrar, fönster och trappor**. En sak som ingen Sim kan nå från tomtens ingång säger "ingen Sim kan nå den".

### Interaktionsmenyer

Enter på ett föremål (eller på en sim) öppnar spelets interaktionsmeny. Pil upp och Pil ned väljer, Enter utför. Poster med fler val öppnar en djupare meny. När menyn stängs är fokus tillbaka på föremålet.

### Rum

| Tangent | Vad den gör |
|---|---|
| Ctrl+L | Rummets planlösning (vid byggmarkören eller kartans markör, annars där den valda simmen står): namn, våning, rutor, gränser, dörrar och fönster; varje dörr och fönster, med sin vägg och rummet bakom, finns i detaljbufferten. Den säger också ljuset i rummet ("ljus 64 %": fönster och lampor), som räknas in i behovet Miljö. |
| Ctrl+Skift+L | Hela huset: våningar och rum med storlek, rutorna inne och ute, sedan vad som bör kollas: vad ett hushåll behöver och saknar (en toalett, en dusch eller ett badkar, ett kylskåp, en spis, en telefon, en brandvarnare, sängar till familjens simmar), rum utan ingång, saker ingen sim når, rum utan fönster eller lampa. Ctrl+Pil upp läser det rad för rad. |

### Tomtens karta

**Ctrl+M** sätter på kartan: en markör som går genom tomten ruta för ruta, med start vid den valda simmen. Varje steg spelar ett ljud för golvet och för varje vägg, staket, räcke, dörr eller fönster runt om.

| Tangent | Vad den gör |
|---|---|
| Pilar | En ruta; med Skift fem. Säger vad som står där och åt vilket håll det är vänt, rummet och golvet när de byts, väggarna, staketen, räckena, dörrarna och fönstren efter sida, trappor och sluttningar. Väggar, staket och fönster stoppar markören; dörrar släpper igenom den. Med ett rum inomhus kommer dess ljus ("ljus 64 %": 0 % är vad spelet räknar som mörkt), som räknas in i behovet Miljö. |
| Alt+Pilar | Samma sak, genom väggar. |
| Komma, punkt | Vad varje steg säger: allt, bara föremål, bara golv (med namn, "Ljus granitplatta"), bara väggar, bara rum. |
| Home | Tillbaka till den valda simmen. |
| Ctrl+Skift+Page Up, Page Down | Våningen ovanför eller nedanför. |
| Enter | Interaktionsmenyn för det som står där. En sak på ett bord eller skrivbord kommer före bordet: datorn, inte dess skrivbord. |
| Ctrl+Enter | Skickar dit den valda simmen (Ctrl+Skift+Enter: spring). |
| Page Down, Page Up (och Skift, Ctrl) | Tomtens föremål som vanligt; kartan går till vart och ett. |
| R | Allt om rutan. Ctrl+L rummets planlösning. |
| Escape eller Ctrl+M | Stänger kartan. |

### Berättaren

Spelet visar många saker bara som bilder. Modden säger dem när de händer och sparar dem i händelsebufferten:

- **Pratbubblor** över simmar: "Carlos tänker: Energi", "Carlos pratar om Politik" (ett samtals bubblor är dess ämnen; en överkryssad: "Carlos klagar på Politik"), en överkryssad tanke ("ingen ..."), skrik, en students huvudämne ("pratar om Biologi") och rubrikerna om relationer ("relationen förbättras", "ny vän", "första kyssen").
- **Vad en måltid saknar**: "Carlos tänker: det behövs en köksbänk" (en ugn, en spis, en grill, en mikrovågsugn).
- **Vägar**: "Carlos kan inte ta sig dit".
- **Besökare vid dörren**: "Elvira står vid dörren och väntar på att bli hälsad på"; hälsa på henne (hennes interaktionsmeny) för att släppa in henne.
- **Önskningar och farhågor**: "Carlos uppfyllde en önskan: Ta en simtur, 500 ambitionspoäng", "Carlos: en farhåga besannades: ...". När en sim frågar en annan om dem: "Josefina önskar: Underhålla", "Josefina fruktar: Eld!".
- **Kyla och värme** (Årstider): "Carlos fryser", "Carlos håller på att frysa: värm upp eller ta in", "Carlos är varm", "Carlos överhettas", och när det går över. Seende spelare ser simmen huttra eller svettas.
- Familjens **handlingar**, **behov** som blir låga eller börjar stiga eller sjunka snabbt ("Carlos: Hunger stiger snabbt"), **besökare** och pengar som betalas eller tas emot. När en handling avbryts och väntar i kön sägs det: "Carlos slutade Sätta sig för Panik; den väntar i kön".
- **Möbler som lämnar tomten** (en inbrottstjuv, utmätningsmannen), med sitt värde.

Din familjs tankar och skrik sägs, och allas skrik. Samtal (vad simmar säger och relationsrubrikerna) sägs som Ctrl+Skift+N väljer; resten hamnar bara i händelsebufferten.

**Ctrl+N** ändrar hur mycket som sägs: allt, bara varningar eller inget. Rader som inte sägs hamnar ändå i händelsebufferten.

**Ctrl+Skift+N** väljer vems samtal som sägs: alla som pratar med din familj (från början), alla på tomten, bara din familj, eller ingen. Det som inte sägs hamnar ändå i händelsebufferten.

Handlingar med en annan sim nämner den simmen, vem som än började: "Carlos: Hälsa, med Elvira".

## Köpläge

F2 öppnar köpläget. Katalogens produkter är knappar: varje produkt säger sitt namn, sitt pris, sin storlek i rutor, den längre sidan först ("2 gånger 1 rutor"), och sina betyg; detaljbufferten innehåller dess beskrivning. Går du förbi en sidas sista produkt (eller före den första) bläddras sidan.

| Tangent | Vad den gör |
|---|---|
| Pil vänster, Pil höger | Katalogens föregående eller nästa sida, från dess första produkt ("sista sidan" i slutet); Pil upp och Pil ned går produkt för produkt. |
| Backspace | Tillbaka från en underkategori (matstolar) till kategorierna. |

Lägets kategorier (komfort, ytor...) och en kategoris underkategorier är en egen grupp, direkt efter lägets verktyg; katalogen räknar upp sina produkter först. Backspace går tillbaka från en underkategori i byggläget också.

### Placera ett föremål

Enter på en produkt plockar upp den. Modden hittar varje plats på tomten där den får plats, åt alla håll, de närmaste den valda simmen först.

| Tangent | Vad den gör |
|---|---|
| Page Down, Page Up (eller Tabb) | Platserna, de närmaste först; varje plats säger sitt rum, de riktningar den får plats i och hur långt bort den är. |
| Ctrl+Page Down, Ctrl+Page Up | De rum som har platser. |
| Skift+Page Down, Skift+Page Up (eller komma, punkt) | Vrider den; riktningen sägs. |
| Ctrl+Skift+Page Down, Page Up | Bredvid tomtens föremål, de närmaste först, vänd mot dem när det går. |
| Pilar | Flyttar den i stället en ruta (Skift: fem): om den får plats, vad den krockar med, rummet när det byts, väggarna runt den, åt vilket håll den är vänd och vad den är vänd mot (även längre bort: "mot Soffa, 3 rutor bort"), rutan; sedan rutans ljud. Väggar, staket och fönster stoppar det; dörrar släpper igenom det. |
| Alt+Pilar | Samma sak, genom väggar. |
| Alt+Page Up, Alt+Page Down | Våningen över eller under. Piltangenterna följer också golvet av sig själva: från ett hus på en grund ner i trädgården och upp på grunden igen; våningen sägs när den ändras ("våning 0: får plats..."). |
| Home | Tillbaka till den valda simmen. |
| Enter | Köper den där; spelet ger dig ett nytt exemplar tills du trycker Escape. |
| Escape | Slutar placera (ett flyttat föremål går tillbaka). |
| Delete | Säljer föremålet du håller; en produkt du inte köpt än läggs undan. |
| R | Säger platsen igen, i sin helhet. |

Platser i den valda simmens rum kommer först, sedan de närmaste. En plats på ett skrivbord, en bänk eller ett bord säger vad föremålet står på ("på Skrivbord"). Dörrar och fönster går bara i väggar: deras platser ligger längs väggarna, och Ctrl+Skift+Page Down sätter ett i den närmaste väggen i sakens rum. Den närmaste rutan där det får plats söks först i markörens rum; en ruta i ett annat rum nämner det rummet.

Ett föremål som tar flera rutor säger hur mycket golv det tar ("tar 2 rutor: 2 från väst till öst, 1 från norr till söder"). Dess första rad, varje vridning och R säger också vilken del av det markören står på och åt vilket håll resten går ("markören på kanten mot väster, den sträcker sig 2 rutor åt öster").

När det inte får plats säger raden varför med spelets egna ord ("Måste stå mot en vägg"), eller vad det krockar med, och slutar med det som skulle fungera: riktningen som får plats på samma ruta ("får plats vriden, vänd mot söder"), annars den närmaste rutan där det får plats ("närmaste plats där den får plats 1 ruta åt norr, vänd mot söder"). Rummets ljus kommer med rummet, som på tomtens karta.

En sittplats ställen börjar där något används sittande, som en dator på ett skrivbord, och sätet vrids mot det: "vänd mot väster, för att använda Dator sittande". När ett föremål har placerats säger moddet hur det kommer att användas: "för att använda Dator sittande", "används från Kontorsstol", "simmar kan nå den" eller "ingen Sim kan nå den".

Om föremålet är kvar i handen efter Enter placerades inget: modden säger det ("Stol placerades inte"), med spelets skäl när det ger ett.

### Flytta och sälja

I köpläge: gå med Page Down till ett av tomtens föremål och tryck Enter: det plockas upp, och samma tangenter ställer det någon annanstans. Delete säljer det. Dess ställen börjar närmast där det stod.

## Byggläge

F3 öppnar byggläget. Dess verktyg och stilar är knappar.

Att trycka på ett verktyg leder till dess stilar, i en grupp med verktygets namn; Tab går tillbaka till verktygen.

### Byggmarkören

Enter på en stil för väggar, staket, underlag, golv eller pooler startar byggmarkören vid den valda simmen. Väggar, staket, underlag och pooler går från hörn till hörn; golv täcker rutor.

| Tangent | Vad den gör |
|---|---|
| Pilar | Ett hörn eller en ruta; med Skift fem. Säger vad som står där, rummet när det byts, golvet (för golv och pooler) eller väggarna, staketen, dörrarna och fönstren som möts i hörnet, en sluttning, sedan var den är. |
| Page Up, Page Down | Nivån ovanför eller nedanför (0 terrängen, 1 golvet på ett underlag). |
| Mellanslag | Markerar början. |
| Enter | Bygger från början till markören; kostnaden sägs. |
| Ctrl+Enter | Tar bort från början till markören. |
| Skift+Enter, Ctrl+Skift+Enter | Med ett golv: lägger hela rummet under markören eller tar bort dess golv. |
| Home | Tillbaka till den valda simmen. |
| R | Allt om markören. |
| Escape | Lämnar markören. |

Markören följer golvet av sig själv, som när du placerar: ut ur ett hus på grund ner i trädgården och tillbaka upp på grunden; nivån sägs när den ändras.

När en vägg har byggts meddelas det om en sim i familjen är instängd i ett rum utan dörr; spelets Ctrl+Z ångrar väggen.

Enter på en väggbeklädnad (**Väggbeklädnader**) startar samma markör, ruta för ruta. Enter tapetserar alla väggar i rummet under markören, på rummets sida (utomhus ytterväggarna); Ctrl+Enter tar bort tapeten igen. Kostnaden sägs; spelets Ctrl+Z ångrar det.

### Dörrar, fönster, trappor och tak

Dörrar, fönster och trappor placeras som möbler, från platserna där de får plats: en dörrs plats säger vilken vägg den sitter i och vilket rum den leder till. Tak: knapparna för automatiska tak på taksidan.

När en dörr har placerats säger modden om simmar kan gå igenom den eller vad som är i vägen. För att ändra den senare, hitta den i **dörrar, fönster och trappor** eller med Ctrl+F: Enter plockar upp den för att flytta den, i köpläge eller med byggläges hand, och Delete tar bort den.

## Ljudsignaler

Byggmarkören, pilarna vid placering och tomtens karta spelar ett kort ljud vid varje steg: golvet (gräs, trä, kakel, heltäckningsmatta, sten, poolkanten, vatten, inget golv på övervåningen: vad golvet är gjort av, enligt dess katalogdefinition), varje sidas vägg, staket, räcke, dörr eller fönster (väst till vänster, öst till höger, norr högre, söder lägre), trappor, en sim eller ett föremål på rutan, en sluttning, ett rumsbyte, tomtens kant och, vid placering, om föremålet får plats. **Ctrl+Skift+S** stänger av och sätter på dem.

## Andra tangenter

| Tangent | Vad den gör |
|---|---|
| Ctrl+Skift+C | Spelets fuskkonsol: dess inmatning är ett textfält; Enter på det ger det tangentbordet, skriv fusket, Enter kör det, och det den skriver läses upp. |
| Ctrl+Skift+V | Lyser upp den valda kontrollen på skärmen, för en seende hjälpare. I boendeläget, med spelets fönster främst, tittar kameran också på den sak på tomten som har fokus och muspekaren går till den. |
| Ctrl+Skift+F12 | Stänger av modden och slår på den igen. Avstängd körs spelet som om modden inte var installerad: ingenting läses upp och alla tangenter går till spelet. När spelet startas om är den påslagen igen. |

## Spelets egna tangenter

Dessa hör till spelet och fungerar fortfarande:

| Tangent | Vad den gör |
|---|---|
| F1, F2, F3, F4, F5 | Boendeläget, köpläget, byggläget, Fotoalbum och Alternativ. |
| P | Paus. |
| 1, 2, 3 | Normal, snabb, snabbaste hastighet. |
| Mellanslag, N | Väljer nästa sim. |
| Z, X | Zoomar in och ut. |
| Ctrl+Z, Ctrl+Y | Ångra och gör om i köp- och byggläge; modden säger pengarna. |

## Inställningar

Moddens inställningar finns i `Sims2Access\Sims2Access.ini` i spelets mapp, avsnittet `[mod]`. Tangenterna som ändrar dem sparar dem direkt.

| Inställning | Värden |
|---|---|
| `narrator` | 2 allt, 1 bara varningar, 0 av (Ctrl+N). |
| `cues` | 1 ljudsignaler på, 0 av (Ctrl+Skift+S). |
| `cue_volume` | Ljudsignalernas volym, 0 till 100 (standard 80). |
| `show_focus` | 1 lyser upp den valda kontrollen på skärmen (Ctrl+Skift+V). |
| `social` | Vems samtal som sägs: 3 allas, 2 alla med din familj, 1 din familj, 0 ingen (Ctrl+Skift+N). |
| `hours` | 1 säger varje ny timme (Ctrl+T). |

## När något går fel

- **Inget tal alls**: starta din skärmläsare före spelet. Moddens logg är `Sims2Access\Sims2Access.log`; skicka med den i din rapport.
- **"Spelversionen stöds inte"**: spelet har uppdaterats; installera moddens nästa version.
- **En tangent gör ingenting**: Ctrl+F1 säger vilka tangenter som fungerar där du är.

## Inte klart än

Ritade tak och terräng i byggläge; expansionernas egna skärmar (universitet, nattliv, företag, årstider, semester, lägenheter, magi) läses än så länge bara av den allmänna navigeringen.
