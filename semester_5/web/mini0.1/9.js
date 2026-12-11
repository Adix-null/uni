let n = 8
n -= 3
console.log(
  Array.from({ length: 2 * n * (n + 3) }, (_, i) => { 
    const x = i % (2 * n), y = i / (2 * n) | 0 
    return x == (2 * n) - 1 ? "\n" : 
      Math.abs(x - n + 1) < (y < n ? y + 1 : 2) ? "*" : " "; 
    }
  ).join("")
)