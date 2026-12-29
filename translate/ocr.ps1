# Reads clean line images with the Windows text reader. Usage: ocr.ps1 dir out.json
param($dir,$out)
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Runtime.WindowsRuntime
$null=[Windows.Media.Ocr.OcrEngine,Windows.Foundation,ContentType=WindowsRuntime];$null=[Windows.Graphics.Imaging.BitmapDecoder,Windows.Graphics,ContentType=WindowsRuntime];$null=[Windows.Storage.StorageFile,Windows.Storage,ContentType=WindowsRuntime]
$as=([System.WindowsRuntimeSystemExtensions].GetMethods()|?{$_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1'})[0]
function Wait-Op($o,$t){$k=$as.MakeGenericMethod($t).Invoke($null,@($o));$k.Wait();$k.Result}
$tag=([Windows.Media.Ocr.OcrEngine]::AvailableRecognizerLanguages|%{$_.LanguageTag}|sort {$_ -notlike 'en*'}|select -First 1)
$e=[Windows.Media.Ocr.OcrEngine]::TryCreateFromLanguage((New-Object Windows.Globalization.Language $tag));$all=@()
foreach($f in Get-ChildItem $dir -Filter *.bmp){$sf=Wait-Op ([Windows.Storage.StorageFile]::GetFileFromPathAsync($f.FullName)) ([Windows.Storage.StorageFile]);$st=Wait-Op ($sf.OpenAsync([Windows.Storage.FileAccessMode]::Read)) ([Windows.Storage.Streams.IRandomAccessStream]);$d=Wait-Op ([Windows.Graphics.Imaging.BitmapDecoder]::CreateAsync($st)) ([Windows.Graphics.Imaging.BitmapDecoder]);$sb=Wait-Op ($d.GetSoftwareBitmapAsync()) ([Windows.Graphics.Imaging.SoftwareBitmap]);$r=Wait-Op ($e.RecognizeAsync($sb)) ([Windows.Media.Ocr.OcrResult]);$st.Dispose()
foreach($l in $r.Lines){foreach($w in $l.Words){$b=$w.BoundingRect;$all+=@{f=$f.BaseName;t=$w.Text;x=$b.X;y=$b.Y;w=$b.Width;h=$b.Height}}}}
[IO.File]::WriteAllText($out,(ConvertTo-Json -Compress -InputObject @($all)))
"read $($all.Count) words with $tag"