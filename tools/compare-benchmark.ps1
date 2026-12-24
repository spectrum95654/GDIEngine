# Compare two CSVs produced on the SAME Windows machine and power configuration.
# No universal thresholds; timings vary with system load.
param([Parameter(Mandatory=$true)][string]$Baseline,[Parameter(Mandatory=$true)][string]$Candidate)
$ErrorActionPreference='Stop'
$culture=[Globalization.CultureInfo]::InvariantCulture
function Number($value) { [double]::Parse($value,$culture) }
$old=@{}
foreach($row in (Import-Csv -LiteralPath $Baseline)) {
    $key="$($row.mode)/$($row.dpi)/$($row.iterations)"
    if($old.ContainsKey($key)){throw "Duplicate baseline row $key"}
    $old[$key]=$row
}
foreach($r in (Import-Csv -LiteralPath $Candidate)) {
    $key="$($r.mode)/$($r.dpi)/$($r.iterations)"
    if(!$old.ContainsKey($key)){Write-Warning "No baseline for $key";continue}
    $b=$old[$key]
    $wall=Number $b.wall_ms
    [pscustomobject]@{
        mode=$r.mode; dpi=$r.dpi; iterations=$r.iterations
        wall_change_pct=if($wall -gt 0){[math]::Round(100*((Number $r.wall_ms)-$wall)/$wall,2)}else{$null}
        cpu_change_ms=(Number $r.cpu_ms)-(Number $b.cpu_ms)
        working_after_bytes=(Number $r.ws_after)-(Number $b.ws_after)
        private_after_bytes=(Number $r.private_after)-(Number $b.private_after)
        candidate_gdi_delta=(Number $r.gdi_after)-(Number $r.gdi_before)
        candidate_user_delta=(Number $r.user_after)-(Number $r.user_before)
    }
}
