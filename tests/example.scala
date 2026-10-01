import ifj26.*

def factorial(n: Int): Int =
  var result = 1 // comment
  while n > 1 do
    result = result * n
    n = n - 1
  result

@main def run(): Unit =
  Ifj.write("vysledek:\t" + factorial(5).toString /* inline */)
  val x = 3.14e2
