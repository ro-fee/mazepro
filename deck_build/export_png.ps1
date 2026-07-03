$ErrorActionPreference = "Stop"
$pptx = (Resolve-Path ".\MazeGame_源码深度解析_修订版.pptx").Path
$outDir = (Resolve-Path ".").Path + "\img"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null
$pp = New-Object -ComObject PowerPoint.Application
$pres = $pp.Presentations.Open($pptx, $true, $false, $false)
for ($i = 1; $i -le $pres.Slides.Count; $i++) {
    $n = "{0:D2}" -f $i
    $pres.Slides.Item($i).Export("$outDir\slide-$n.png", "PNG", 1600, 900)
}
$pres.Close()
$pp.Quit()
Write-Output ("EXPORTED " + $pres.Slides.Count + " slides")
