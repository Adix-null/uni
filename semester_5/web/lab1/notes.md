XML tinka dokumentams su kompleksiškomis reikšmėmis, pvz aprašyti visoms traukinio dalių techninėms specifikacijoms, JSON - paprastesniems, greitesniems duomenų poreikiams kaip traukinio bilieto informacija.

XPATH:
1.  - ```//s:sekcija[@pavadinimas="B1"]```
    - ```//s:sekcija[@pavadinimas="B1"]/ancestor::vagonas```
    - ```//s:sekcija[@pavadinimas="B1"]/descendant::s:vieta```
    - ```//s:sekcija[@pavadinimas="B1"]/following-sibling::s:sekcija```
    - ```//s:sekcija[@pavadinimas="B1"]/preceding-sibling::s:sekcija```
    - ```//s:sekcija[@pavadinimas="B1"]/following::s:vieta```
    - ```//s:sekcija[@pavadinimas="B1"]/preceding::s:vieta/s:kaina```
    - ```//s:sekcija[@pavadinimas="B1"]/attribute::*```
2.  Vagonai, kurie bus ištraukti iš cirkuliacijos anksčiau nei K11795: ```//vagonas[xs:date(nutraukimo_data) < xs:date(//vagonas[@id='K11795']/nutraukimo_data)]``` 
3. ```count(//*[text()])```
4.  - ```//s:sekcija[@pavadinimas="A1"]/s:vietu_kiekis div //s:sekcija[@pavadinimas="A1"]/s:lovu_kiekis < 2.8 ```
    - ```sum(//vagonas[tipas="krovininis"]/svoris_t) + //vagonas[tipas="keleivinis"]/svoris_t```
    - ```//s:vieta[s:kaina=18]```
5.  - ```//vagonas[tipas="keleivinis"]```: \
    ```<vagonas id="LT-7312">``` 
    
    - ```//vagonas[tipas="keleivinis"]/child::s:sekcija[s:vietu_kiekis > 20]```: \
    ```<s:sekcija pavadinimas="B1">```

    - ```//vagonas[tipas="keleivinis"]/child::s:sekcija[s:vietu_kiekis > 20]/attribute::pavadinimas```: \
    ```B1```
6. - ```//s:sekcija[s:klase!="antra"]```
7. Patikrina ar logiškai kiekvieno vagono nutraukimo data vėliau už pagaminimo: ```not(//vagonas/pagaminimo_data > //vagonas/nutraukimo_data)```
8. Sistema, skaitanti gautą xml traukinio specifikacijų dokumentą, gali nesudėtingai surasti dalies ar sub-dalies specifikacijas viena eilute kaip kėbulo išorinės sienos plotį. Su turimu xml dokumentu galima surasti visus pakeitimo reikalaujančius vagonus, kurių nutraukimo data anksčiau nei 1 metai nuo dabar.