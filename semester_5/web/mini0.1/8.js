function dazniausias(v) {
  const pasikartojimai = new Map()
  for (const v_i of v) 
  {
    const saugu = pasikartojimai.get(v_i) || 0
    pasikartojimai.set(v_i, saugu + 1)
  }
  const max = Math.max(...pasikartojimai.values())
  return v.find(v_i => pasikartojimai.get(v_i) === max)
}