### XML Schema:

1. Paprastas gamybos datos tipas, apribojantis xs:date.
```xsd
<xs:simpleType name="GamybosDataTipas">
    <xs:restriction base="xs:date">
        <xs:minInclusive value="1950-01-01"/>
    </xs:restriction>
</xs:simpleType>
```
2. Vagonų eiliškumo sąrašas.
```xsd
<xs:simpleType name="VagonuEiliskumasTipas">
    <xs:list itemType="t:VagonoIdTipas"/>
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
6. Mišraus tipo mano originaliam xml faile nėra, bet galėtų būti pvz 
```xml
<pastaba>
    Patikrinti stabdžius iki 
    <data>2026-12-01</data>. Skubu: <svarbu>true</svarbu>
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

1. 