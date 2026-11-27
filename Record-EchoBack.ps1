param(
    [string]$Port = 'COM9',
    [string]$Dataset = (Join-Path $PSScriptRoot 'dataset'),
    [ValidateSet('train', 'test')][string]$Split = 'train',
    [ValidateRange(1, 100)][int]$Count = 4
)

$ErrorActionPreference = 'Stop'

function Save-Wav([string]$Path, [byte[]]$Pcm) {
    $file = [IO.File]::Open($Path, [IO.FileMode]::CreateNew)
    $writer = [IO.BinaryWriter]::new($file)
    try {
        $ascii = [Text.Encoding]::ASCII
        $writer.Write($ascii.GetBytes('RIFF'))
        $writer.Write([uint32](36 + $Pcm.Length))
        $writer.Write($ascii.GetBytes('WAVEfmt '))
        $writer.Write([uint32]16)
        $writer.Write([uint16]1)
        $writer.Write([uint16]1)
        $writer.Write([uint32]8000)
        $writer.Write([uint32]16000)
        $writer.Write([uint16]2)
        $writer.Write([uint16]16)
        $writer.Write($ascii.GetBytes('data'))
        $writer.Write([uint32]$Pcm.Length)
        $writer.Write($Pcm)
    } finally {
        $writer.Dispose()
    }
}

$serial = [IO.Ports.SerialPort]::new($Port, 115200)
$serial.DtrEnable = $true
$serial.ReadTimeout = 5000
$serial.WriteTimeout = 5000
try {
    $serial.Open()
    foreach ($label in 'background', 'reverse_alarm', 'speech') {
        $target = Join-Path (Join-Path $Dataset $label) $Split
        [IO.Directory]::CreateDirectory($target) | Out-Null
        for ($index = 1; $index -le $Count; $index++) {
            $prompt = switch ($label) {
                'background' { 'Keep the usual background running' }
                'reverse_alarm' { 'Start a loop of the alarm over the background' }
                'speech' { 'Speak a sentence or start looped speech over the background' }
            }
            Write-Host "$label $index/$Count. $prompt and keep it going until Saved."
            Read-Host 'Press Enter when ready' | Out-Null
            $serial.DiscardInBuffer()
            $serial.Write('R')

            $deadline = [DateTime]::UtcNow.AddSeconds(6)
            do {
                $line = $serial.ReadLine().Trim()
                if ($line -eq 'ERROR,record_overrun') { throw 'The STM32 missed a sampling deadline. No WAV was saved for this take.' }
                if ([DateTime]::UtcNow -ge $deadline) {
                    throw 'No PCM reply. Verify that the recorder firmware is flashed and the correct COM port is selected.'
                }
            } until ($line -eq 'PCM,8000,16384')

            $pcm = [byte[]]::new(16384)
            $received = 0
            while ($received -lt $pcm.Length) {
                $received += $serial.Read($pcm, $received, $pcm.Length - $received)
            }
            $minimum = 32767
            $maximum = -32768
            $clipped = 0
            for ($offset = 0; $offset -lt $pcm.Length; $offset += 2) {
                $sample = [BitConverter]::ToInt16($pcm, $offset)
                $minimum = [Math]::Min($minimum, [int]$sample)
                $maximum = [Math]::Max($maximum, [int]$sample)
                if ($sample -eq -32768 -or $sample -eq 32752) { $clipped++ }
            }
            $name = [Guid]::NewGuid().ToString('N') + '.wav'
            Save-Wav (Join-Path $target $name) $pcm
            Write-Host ('Saved {0}  peak-to-peak={1}  ADC rail hits={2}/8192' -f $name, ($maximum - $minimum), $clipped)
        }
    }
} finally {
    $serial.Dispose()
}
