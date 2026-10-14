XML Schema:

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
5. Apribojimo principas sako, jog tenkinant išvestinį tipą turi būti tenkinamas ir jo bazinis tipas. Blogas pavyzdys, nes :
```xsd

```
Jį reikia pataisyti taip:
```xsd

```
6. 