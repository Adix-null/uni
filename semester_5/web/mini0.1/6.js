function rusiuoti(zodziai) 
{
  let rezultatas = zodziai
  for (let i = 1; i < rezultatas.length; i++) 
  {
    let einamasis = rezultatas[i]
    let j = i - 1
    while (j >= 0 && rezultatas[j].length > einamasis.length) 
    {
      rezultatas[j + 1] = rezultatas[j]
      j--
    }
    rezultatas[j + 1] = einamasis
  }
  return rezultatas
}

console.log(rusiuoti(["programavimas", "katė", "JavaScript", "namas", "IT"]))