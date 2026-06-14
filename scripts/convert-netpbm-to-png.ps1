param(
    [Parameter(Mandatory = $true)]
    [string] $InputPath,

    [Parameter(Mandatory = $true)]
    [string] $OutputPath
)

$ErrorActionPreference = "Stop"

Add-Type -AssemblyName System.Drawing

$inputFullPath = [System.IO.Path]::GetFullPath($InputPath)
$outputFullPath = [System.IO.Path]::GetFullPath($OutputPath)
$bytes = [System.IO.File]::ReadAllBytes($inputFullPath)
$index = 0

function Is-Whitespace([byte] $value) {
    return $value -eq 9 -or $value -eq 10 -or $value -eq 13 -or $value -eq 32
}

function Skip-Ignored {
    while ($script:index -lt $script:bytes.Length) {
        if (Is-Whitespace $script:bytes[$script:index]) {
            $script:index++
            continue
        }

        if ($script:bytes[$script:index] -eq [byte][char]'#') {
            while ($script:index -lt $script:bytes.Length -and $script:bytes[$script:index] -ne 10) {
                $script:index++
            }
            continue
        }

        break
    }
}

function Read-Token {
    Skip-Ignored
    if ($script:index -ge $script:bytes.Length) {
        throw "Unexpected end of file while reading token."
    }

    $start = $script:index
    while ($script:index -lt $script:bytes.Length -and -not (Is-Whitespace $script:bytes[$script:index]) -and $script:bytes[$script:index] -ne [byte][char]'#') {
        $script:index++
    }

    return [System.Text.Encoding]::ASCII.GetString($script:bytes, $start, $script:index - $start)
}

function Read-IntToken {
    return [int](Read-Token)
}

function Scale-ToByte([int] $value, [int] $maxValue) {
    if ($maxValue -le 0) {
        return 0
    }
    if ($value -lt 0) {
        $value = 0
    }
    if ($value -gt $maxValue) {
        $value = $maxValue
    }
    return [int](($value * 255 + [int]($maxValue / 2)) / $maxValue)
}

function Read-BinarySample([int] $maxValue) {
    if ($script:index -ge $script:bytes.Length) {
        throw "Unexpected end of binary pixel data."
    }

    if ($maxValue -le 255) {
        $value = $script:bytes[$script:index]
        $script:index++
        return Scale-ToByte $value $maxValue
    }

    if ($script:index + 1 -ge $script:bytes.Length) {
        throw "Unexpected end of 16-bit binary pixel data."
    }

    $value = $script:bytes[$script:index] * 256 + $script:bytes[$script:index + 1]
    $script:index += 2
    return Scale-ToByte $value $maxValue
}

$magic = Read-Token
$width = Read-IntToken
$height = Read-IntToken

if ($width -le 0 -or $height -le 0) {
    throw "Invalid image dimensions."
}

$maxValue = 1
if ($magic -ne "P1" -and $magic -ne "P4") {
    $maxValue = Read-IntToken
}

$bitmap = New-Object System.Drawing.Bitmap($width, $height, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)

try {
    switch ($magic) {
        "P1" {
            for ($y = 0; $y -lt $height; $y++) {
                for ($x = 0; $x -lt $width; $x++) {
                    $bit = Read-IntToken
                    $value = if ($bit -eq 1) { 0 } else { 255 }
                    $bitmap.SetPixel($x, $y, [System.Drawing.Color]::FromArgb($value, $value, $value))
                }
            }
        }
        "P2" {
            for ($y = 0; $y -lt $height; $y++) {
                for ($x = 0; $x -lt $width; $x++) {
                    $value = Scale-ToByte (Read-IntToken) $maxValue
                    $bitmap.SetPixel($x, $y, [System.Drawing.Color]::FromArgb($value, $value, $value))
                }
            }
        }
        "P3" {
            for ($y = 0; $y -lt $height; $y++) {
                for ($x = 0; $x -lt $width; $x++) {
                    $r = Scale-ToByte (Read-IntToken) $maxValue
                    $g = Scale-ToByte (Read-IntToken) $maxValue
                    $b = Scale-ToByte (Read-IntToken) $maxValue
                    $bitmap.SetPixel($x, $y, [System.Drawing.Color]::FromArgb($r, $g, $b))
                }
            }
        }
        "P4" {
            Skip-Ignored
            $bytesPerRow = [int][Math]::Ceiling($width / 8.0)
            for ($y = 0; $y -lt $height; $y++) {
                for ($byteIndex = 0; $byteIndex -lt $bytesPerRow; $byteIndex++) {
                    if ($script:index -ge $script:bytes.Length) {
                        throw "Unexpected end of binary PBM data."
                    }
                    $packed = $script:bytes[$script:index]
                    $script:index++
                    for ($bit = 0; $bit -lt 8; $bit++) {
                        $x = $byteIndex * 8 + $bit
                        if ($x -ge $width) {
                            break
                        }
                        $isBlack = ($packed -band (1 -shl (7 - $bit))) -ne 0
                        $value = if ($isBlack) { 0 } else { 255 }
                        $bitmap.SetPixel($x, $y, [System.Drawing.Color]::FromArgb($value, $value, $value))
                    }
                }
            }
        }
        "P5" {
            Skip-Ignored
            for ($y = 0; $y -lt $height; $y++) {
                for ($x = 0; $x -lt $width; $x++) {
                    $value = Read-BinarySample $maxValue
                    $bitmap.SetPixel($x, $y, [System.Drawing.Color]::FromArgb($value, $value, $value))
                }
            }
        }
        "P6" {
            Skip-Ignored
            for ($y = 0; $y -lt $height; $y++) {
                for ($x = 0; $x -lt $width; $x++) {
                    $r = Read-BinarySample $maxValue
                    $g = Read-BinarySample $maxValue
                    $b = Read-BinarySample $maxValue
                    $bitmap.SetPixel($x, $y, [System.Drawing.Color]::FromArgb($r, $g, $b))
                }
            }
        }
        default {
            throw "Unsupported NETpbm magic number '$magic'."
        }
    }

    $outputDirectory = [System.IO.Path]::GetDirectoryName($outputFullPath)
    if ($outputDirectory -and -not [System.IO.Directory]::Exists($outputDirectory)) {
        [System.IO.Directory]::CreateDirectory($outputDirectory) | Out-Null
    }

    $bitmap.Save($outputFullPath, [System.Drawing.Imaging.ImageFormat]::Png)
    Write-Host "Saved: $outputFullPath"
}
finally {
    $bitmap.Dispose()
}
