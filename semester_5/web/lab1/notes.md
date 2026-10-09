XML paaiškinimai: \
2. Atributas - žymos savybė, pasakanti kažką paprasto apie pačio elemento savybes, o ne sub-duomenis esančius joje, kurie patys galimai gali turėti atributus. Todėl prasminga atributus yra naudoti aprašyti meta-duomenims, kaip id, pavadinimui ar rato gamintojui, ką aš ir padariau. \
5. Duomuo yra vertė, kurią norime išsaugoti. Duomens aprašas tiesiog ją apibūdinantis pavadinimas, dėl to reikia rašyti ```<spalva>Raudona</spalva>```, o ne ```<Raudona/>```. \
8. XML tinka dokumentams su kompleksiškomis reikšmėmis, pvz aprašyti visoms traukinio dalių techninėms specifikacijoms skirtas pateikti inžinerijos programai. \
   JSON - paprastesniems, greitesniems duomenų poreikiams kaip traukinio bilieto informacijos siuntimas jį perkant internetu.

XPATH:
1.  - ```//s:sekcija[@pavadinimas="B1"]``` Sekcija, kurios pavadinimo atributo vertė B1.
    - ```//s:sekcija[@pavadinimas="B1"]/ancestor::vagonas``` B1 sekcijos tėvinis elementas vagonas.
    - ```//s:sekcija[@pavadinimas="B1"]/descendant::s:vieta``` B1 sekcijos vieta s vardų srityje.
    - ```//s:sekcija[@pavadinimas="B1"]/following-sibling::s:sekcija``` Sekcija, einanti po B1.
    - ```//s:sekcija[@pavadinimas="B1"]/preceding-sibling::s:sekcija``` Sekcija, einanti prieš B1.
    - ```//s:sekcija[@pavadinimas="B1"]/following::s:vieta``` Vietos žyma, einantis po B1.
    - ```//s:sekcija[@pavadinimas="B1"]/preceding::s:vieta``` Vieta, einanti prieš B1.
    - ```//s:sekcija[@pavadinimas="B1"]/attribute::*``` Visi B1 sekcijos atributai.
2.  ```//vagonas[xs:date(nutraukimo_data) < xs:date(//vagonas[@id='K11795']/nutraukimo_data)]``` Vagonai, kurie bus ištraukti iš cirkuliacijos anksčiau nei K11795. Pasirenkama taip: išsirenkamos visos vagono žymės, joms taikomas atributo filtras. Filtras atrenka tik tuos vagonus, kurių nutraukimo_datos žyma yra anksčiau, nei vagono su id K11795. Datoms lyginti yra naudojama Xml Schema (xs) xs:date.
3.  - ```count(//*[text()])```
    - ```sum(//s:lovu_kiekis)``` Lovų kiekis, esantis visame traukinyje.
    - ```sum(//*)``` Grąžins 28 dėl xpath konvertavimo į stringą. //* pasirenka visus 3 elementus, a b ir c. b ir c interpretuojami kaip skaičiai, 2 ir 3, tačiau šakninis elementas a turi tekstinę vertę "23", kuri konvertuojama į 23, dėl to suma 23 + 2 + 3 = 28. 
4.  - ```//s:sekcija[@pavadinimas="A1"]/s:vietu_kiekis div //s:sekcija[@pavadinimas="A1"]/s:lovu_kiekis < 2.8 ```
    - ```sum(//vagonas[tipas="krovininis"]/svoris_t) + //vagonas[tipas="keleivinis"]/svoris_t```
    - ```//s:vieta[s:kaina=18]```
    Jei yra vykdoma aritmetinė operacija, argumentas yra bandomas konvertuoti į skaičių, jei neišeina jis tampa NaN. Išskirtinis atvejis su loginėm operacijom = ir !=, jei lyginami 2 stringai jie tiesiog paprastai palyginami. 5 < "kuku" grąžins false dėl automatinių tipų konversijos. Pagal < galima matyti, kad galutinė išraiška yra bool. < ima 2 skaičius kaip argumentus. 5 yra skaičius, tačiau "kuku" nėra, todėl vyksta konversija į skaičių, bet ji nepavyksta ir "kuku" tampa NaN. Predikatas tampa 5 < NaN, ir kadangi NaN lyginti su skaičiu neprasminga pagal IEEE 754 standartą, operacija gražina false.
5.  - ```//vagonas[tipas="keleivinis"]```: \
    ```<vagonas id="LT-7312">``` 
    
    - ```//vagonas[tipas="keleivinis"]/child::s:sekcija[s:vietu_kiekis > 20]```: \
    ```<s:sekcija pavadinimas="B1">```

    - ```//vagonas[tipas="keleivinis"]/child::s:sekcija[s:vietu_kiekis > 20]/attribute::pavadinimas```: \
    ```B1```
6. - ```//s:klase != "antra"``` Lyginant aibę su stringu, jei bent vienas aibės elementas lyginant jį su kitu stringu grąžina true, visas predikatas bus true, priešingu atveju false.
   - ```//s:kaina = 25``` Lyginant aibę su skaičiumi visi aibės elementai konvertuojami iš stringo į skaičių, ir lyginamas stringas su skaičiumi. Stringas bandomas konvertuoti, jei nepavyksta tampa NaN. NaN = bet kas grąžins false, o NaN != bet kas grąžins true. Jeigu bent vienas elementas lyginamas su kitu skaičiumi grąžins true, visas predikatas bus true, priešingu atveju false. \
   - ```//vagonas = (1=1) ``` Lyginant aibę ir loginę reikšmę, aibė grąžins true jei ji yra netuščia, priešingu atveju false.
   - ```//s:lovu_kiekis = //s:kaina``` Lyginant dvi aibes grąžinama true, jeigu egzistuoja bent vienos žymės sankirta tarp aibių, priešingu atveju ne. Jeigu aibė tuščia, negali egzistuoti jokia sankirta, dėl to visada bus false. 
7. ```not(//vagonas/pagaminimo_data > //vagonas/nutraukimo_data)``` Patikrina ar yra bent vienas vagonas, kuris bus pagamintas vėliau, nei baigs galioti kažkuris vagonas. Datos ir skaičiai \
Lyginant dvi aibes su > ir < operatoriais grąžinama true, jeigu egzistuoja bent viena aibių elementų kombinacija, kurios elementus konvertavus į skaičius bus true, priešingu atveju grąžinama false.
8. Sistema, skaitanti gautą xml traukinio specifikacijų dokumentą, gali nesudėtingai surasti dalies ar sub-dalies specifikacijas viena eilute, kaip kėbulo išorinės sienos plotį. Su turimu xml dokumentu galima surasti visus pakeitimo reikalaujančius vagonus, kurių nutraukimo data anksčiau nei 1 metai nuo dabar.