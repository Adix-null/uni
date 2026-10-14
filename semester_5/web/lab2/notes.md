XML Schema:

1. Paprastas gamybos datos tipas, apribojantis xs:date
```xsd
<xs:simpleType name="GamybosDataTipas">
    <xs:restriction base="xs:date">
        <xs:minInclusive value="1950-01-01"/>
    </xs:restriction>
</xs:simpleType>
```
2. Vagonų eiliškumo sąrašas
```xsd
<xs:simpleType name="VagonuEiliskumasTipas">
    <xs:list itemType="t:VagonoIdTipas"/>
</xs:simpleType>
```
3.1. Bazinis PiniguSumaTipas, iš jo išvestas KainaTipas su apribojimu kad suma < 500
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
3.2. Bazinis KainaTipas, iš jo išsiveda KainaSuNuolaidaTipas kuris prideda nebūtiną nuolaidos atributą
```xsd
<xs:complexType name="KainaSuNuolaidaTipas">
    <xs:simpleContent>
        <xs:extension base="s:KainaTipas">
            <xs:attribute name="nuolaida_proc" type="s:ProcentaiTipas" use="optional"/>
        </xs:extension>
    </xs:simpleContent>
</xs:complexType>
```
4.1
```xsd

```