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
2.  -
8. Sistema, skaitanti gautą xml traukinio specifikacijų dokumentą, gali nesudėtingai surasti dalies ar sub-dalies specifikacijas viena eilute kaip ...  