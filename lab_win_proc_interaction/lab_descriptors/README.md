LAB1

TASK1A
  $p1 = Start-Process -FilePath ".\task1a.exe" -ArgumentList "A" -NoNewWindow -PassThru; $p2 = Start-Process -FilePath ".\task1a.exe" -ArgumentList "B" -NoNewWindow -PassThru; Wait-Process -Id $p1.Id,$p2.Id

TASK1B
