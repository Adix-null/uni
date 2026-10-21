### XML Schema:

1. Paprastas gamybos datos tipas, apribojantis xs:date.
```xsd
<xs:simpleType name="GamybosDataTipas">
    <xs:restriction base="xs:date">
        <xs:minInclusive value="1950-01-01"/>
    </xs:restriction>
</xs:simpleType>
```
2. Vietos numerių sąrašas, numeris positiveInteger tipo.
```xsd
<xs:simpleType name="VietuNumeriuSarasasTipas">
    <xs:list itemType="s:VietosNumerisTipas"/>
</xs:simpleType>
```
3.1. Bazinis PiniguSumaTipas, iš jo išvestas KainaTipas su apribojimu kad suma < 500.
```xsd
<xs:complexType name="KainaTipas">
    <xs:simpleContent>
        <xs:restriction base="s:PiniguSumaTipas">
            <xs:maxInclusive value="500"/>
            <xs:attribute name="valiuta" type="s:ValiutaTipas" use="required"/>
        </xs:restriction>
    </xs:simpleContent>
</xs:complexType>
```
3.2. Bazinis KainaTipas, iš jo išsiveda KainaSuNuolaidaTipas kuris prideda nebūtiną nuolaidos atributą.
```xsd
<xs:complexType name="KainaSuNuolaidaTipas">
    <xs:simpleContent>
        <xs:extension base="s:KainaTipas">
            <xs:attribute name="nuolaida_proc" type="s:ProcentaiTipas" use="optional"/>
        </xs:extension>
    </xs:simpleContent>
</xs:complexType>
```
4.1 Bazinis RatuRinkinysTipas, iš jo išsiveda RataiTipas su kuriuo gamintojas privalomas.
```xsd
<xs:complexType name="RataiTipas">
    <xs:complexContent>
        <xs:restriction base="t:RatuRinkinysTipas">
            <xs:sequence>
                <xs:element name="medžiaga" type="t:RatuMedziagaTipas"/>
                <xs:element name="tarpas_mm" type="t:TarpasTipas"/>
                <xs:element name="diametras_cm" type="t:RatoDiametrasTipas"/>
            </xs:sequence>
            <xs:attribute name="gamintojas" type="t:GamintojasTipas" use="required"/>
        </xs:restriction>
    </xs:complexContent>
</xs:complexType>
```
4.2 Bazinis RiedmuoTipas, iš jo išeina VagonasTipas, prideda elementą pasirinktinai nuo elemento ir prikabintas_prie atributą.
```xsd
<xs:complexType name="VagonasTipas">
    <xs:complexContent>
        <xs:extension base="t:RiedmuoTipas">
            <xs:choice>
                <xs:element name="galia_MW" type="t:GaliaTipas"/>
                <xs:element name="krovinys" type="t:KrovinysTipas"/>
                <xs:element ref="s:sekcija" maxOccurs="unbounded"/>
            </xs:choice>
            <xs:attribute name="prikabintas_prie" type="t:VagonoIdTipas" use="optional"/>
        </xs:extension>
    </xs:complexContent>
</xs:complexType>
```
5. Apribojimo principas sako, jog tenkinant išvestinį tipą turi būti tenkinamas ir jo bazinis tipas. Šitame pavizdyje NetinkamiRataiTipas žymėje tarpas_mm yra nustatomas kaip xs:string, tačiau bazėje t:RatuRinkinysTipas jis yra xs:positiveInteger, dėl to nesutampa ir metama klaida. Norint ištaisyti reikia sutapatinti tipus pakeičiant tarpas_mm bazėje į xs:string arba čia į xs:positiveInteger.
```xsd
<xs:schema xmlns:xs="http://www.w3.org/2001/XMLSchema"
    xmlns:t="https://traukiniai.lt/traukinys"
    targetNamespace="https://traukiniai.lt/traukinys"
    elementFormDefault="qualified">

    <xs:include schemaLocation="traukinys.xsd"/>

    <xs:complexType name="NetinkamiRataiTipas">
        <xs:complexContent>
            <xs:restriction base="t:RatuRinkinysTipas">
                <xs:sequence>
                    <xs:element name="medžiaga" type="xs:string"/>
                    <xs:element name="tarpas_mm" type="xs:string"/>
                    <xs:element name="diametras_cm" type="xs:decimal"/>
                </xs:sequence>
            </xs:restriction>
        </xs:complexContent>
    </xs:complexType>
</xs:schema>
```
6. Mišraus tipo pastabos tekstas su data ir boolean.
```xml
<pastaba>
    Patikrinti stabdžius iki <data>2026-12-01</data>. Skubu: <svarbu>true</svarbu>
</pastaba>
```
Ir aprašyta
```xsd
<xs:complexType name="PastabaTipas" mixed="true">
    <xs:choice minOccurs="0" maxOccurs="unbounded">
        <xs:element name="svarbu" type="xs:boolean"/>
        <xs:element name="data" type="xs:date"/>
    </xs:choice>
</xs:complexType>
``` 

7. Vagono tipe gali būti Galia_MW, krovinys arba bet kiek s:sekcija elementų.
```xsd
<xs:complexType name="VagonasTipas">
    <xs:complexContent>
        <xs:extension base="t:RiedmuoTipas">
            <xs:choice>
                <xs:element name="galia_MW" type="t:GaliaTipas"/>
                <xs:element name="krovinys" type="t:KrovinysTipas"/>
                <xs:element ref="s:sekcija" maxOccurs="unbounded"/>
            </xs:choice>
            <xs:attribute name="prikabintas_prie" type="t:VagonoIdTipas" use="optional"/>
        </xs:extension>
    </xs:complexContent>
</xs:complexType>
```
8. prikabintas_prie yra nuoroda į kitą vagoną, kurio raktas yra vagonoIdRaktas. 
```xsd
<xs:element name="traukinys" type="t:TraukinysTipas">
    <xs:key name="vagonoIdRaktas">
        <xs:selector xpath="t:vagonas"/>
        <xs:field xpath="@id"/>
    </xs:key>
    <xs:keyref name="prikabintasPrieNuoroda" refer="t:vagonoIdRaktas">
        <xs:selector xpath="t:vagonas"/>
        <xs:field xpath="@prikabintas_prie"/>
    </xs:keyref>
</xs:element>
```
9. Visi tipai užvadinti ir priklauso vienai iš vardų sričių, sekcijos srities schema atskiram faile.

### JSON schema: 

1. 4 skirtingi panaudoti tipai:
- string: ```"gamintojas": { "type": "string", "minLength": 1 }```
- number: ```"tarpas_mm": { "type": "number", "minimum": 1000 }```
- integer: ``` "lovu_kiekis": { "type": "integer", "minimum": 0 }```
- array:
```json 
"sekcija": { 
    "type": "array", 
    "minItems": 1, 
    "items": { 
        "$ref": "#/definitions/sekcija" 
    } 
}
```
2. Enum panaudojamas galimoms klasių kategorijoms: ```"klase": { "enum": ["pirma", "antra", "trečia"] }```
3. 4 valiacijos raktažodžiai:
- required, vieta privalo turėti laukus kaina ir pamusalas: 
```json
"vieta": {
      "type": "object",
      "required": ["kaina", "pamusalas"],
      ...
}
```
- minimum: sekcija turi turėti bent vieną vietą ```"vietu_kiekis": { "type": "integer", "minimum": 1 }```
- minLength: gamintojo laukas turi turėti kažkiek raidžių ```"gamintojas": { "type": "string", "minLength": 1 }```
- exclusiveMinimum: svoris turi būti daugiau už 0 tonų ```"svoris_t": { "type": "number", "exclusiveMinimum": 0 }```
4. (schema.json faile man reikia rašyti du \ , realioje regex išraiškoje rašomas tik 1)
- Traukinio id turi būti 2 didžiosios raidės, 2 skaičiai, brūkšnys, 1 didžioji raidė, 2 skaičiai:  ```"[A-Z]{2}\d{2}-[A-Z]\d{2}"```
- Vienas iš vagono formatų, 2 didžiosios raidės, brūkšnys, ir 4 skaičiai: ```[A-Z]{2}-\\d{4}```
5. 
- allOf, oneOf: sujungia vagono bendrus elementus ir būtent vieną iš specifinio vagono elementų: 
```json
"allOf": [
    { "$ref": "#/definitions/vagonoBendri" },
    {
        "oneOf": [
            { "$ref": "#/definitions/lokomotyvas" },
            { "$ref": "#/definitions/keleivinis" },
            { "$ref": "#/definitions/krovininis" }
        ]
    }
]
```
- anyOf: vagono id turi atitikti kažkurį, arba kažkuriuos, formatus: 
```json
"anyOf": [
    { "pattern": "^[A-Z]{2}-\\d{4}$" },
    { "pattern": "[A-Z]{2}-[A-Z]{2}-\\d{4}" },
    { "pattern": "^K\\d{5}$" }
]
```
6. definitions: Yra objektas "definitions", laikantis objektų aprašymus. Naudojant $ref jie yra perpanaudojami, kad nerašyti to pačio 2 kartus:
```json
"definitions": {
    "data": {
        "description": "Data formatu YYYY-MM-DD",
        "type": "string",
        "pattern": "^\\d{4}-\\d{2}-\\d{2}$"
    },
    ...
},
...
"pagaminimo_data": { "$ref": "#/definitions/data" },
"nutraukimo_data": { "$ref": "#/definitions/data" },
```