# Run from the project folder in Developer PowerShell.
# Build all three structures with the same optimization settings.
# cl /nologo /std:c++17 /EHsc /O2 /W4 /Fe:orderflow-bench.exe src\main.cpp src\bst.cpp src\hash.cpp src\csv_loader.cpp benchmarks\benchmark.cpp
# Then run .\benchmarks\run.ps1

$ErrorActionPreference = 'Stop'
if (-not (Test-Path -LiteralPath '.\orderflow-bench.exe')) {
    throw 'Build orderflow-bench.exe from the project folder first.'
}
if (-not (Test-Path -LiteralPath '.\data\generated\orders.csv')) {
    throw 'Generate data/generated/orders.csv before starting the benchmark.'
}

$results = foreach ($size in 10000, 25000, 50000, 100000) {
    $reference = $null
    for ($trial = 1; $trial -le 3; $trial++) {
        # Each structure runs first, second and third once per dataset size.
        $names = switch ($trial) {
            1 { 'Array', 'BST', 'Hash' }
            2 { 'BST', 'Hash', 'Array' }
            3 { 'Hash', 'Array', 'BST' }
        }
        foreach ($name in $names) {
            $output = & .\orderflow-bench.exe --benchmark $name $size
            if ($LASTEXITCODE -ne 0 -or $output.Count -ne 2) {
                throw "Benchmark failed for $name at $size orders."
            }
            $row = $output | ConvertFrom-Csv
            if ($row.structure -ne $name -or $row.orders -ne "$size" -or
                $row.operations -ne '10000' -or -not $row.answer_check) {
                throw "Unexpected results for $name at $size orders."
            }
            $answers = $row.counted, $row.retrieved, $row.dispatched, $row.answer_check -join ','
            if ($null -eq $reference) {
                $reference = $answers
            } elseif ($answers -ne $reference) {
                throw "Results disagree at $size orders. Check the structures before comparing speed."
            }
            $row | Add-Member -NotePropertyName trial -NotePropertyValue $trial
            $row
        }
    }
    Write-Host "PASS - $size orders, 3 trials per structure"
}

# Write the CSV only after every comparison has passed.
if ($results.Count -ne 36) { throw 'Expected 36 trials. Check the runner.' }
$csvPath = '.\benchmarks\array_bst_hash.csv'
if ($PSVersionTable.PSVersion.Major -lt 6) {
    $results | Export-Csv -LiteralPath $csvPath -NoTypeInformation -Encoding UTF8
} else {
    $results | Export-Csv -LiteralPath $csvPath -Encoding UTF8
}
$results | Format-Table orders, structure, trial, build_ms, mixed_ms, peak_ram_mb
Write-Host "Saved $($results.Count) rows to benchmarks/array_bst_hash.csv"
