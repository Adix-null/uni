let n = 2027

const simboliai = [
  [1000, "M"], 
  [900, "CM"], 
  [500, "D"], 
  [400, "CD"],
  [100, "C"], 
  [90, "XC"], 
  [50, "L"], 
  [40, "XL"],
  [10, "X"], 
  [9, "IX"], 
  [5, "V"], 
  [4, "IV"],
  [1, "I"]
]
let rezultatas = ""

for (const [skaicius, simbolis] of simboliai) {
  const kiekis = Math.floor(n / skaicius)
  rezultatas += simbolis.repeat(kiekis)
  n %= skaicius
}

console.log(rezultatas)