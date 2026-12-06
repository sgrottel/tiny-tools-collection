<#
.SYNOPSIS
    Uses the Github CLI to download most current artifacts for a next release

.DESCRIPTION
    Uses the Github CLI to download most current artifacts for a next release.
    Make sure `gh` is installed and authenticated.

.PARAMETER OutputDir
    Optional path to an existing destination directory.
    Defaults to the current user's Downloads folder.

.EXAMPLE
    .\collect-release-artifacts.ps1 -outputDir "C:\temp\artifacts"
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $false)]
    [string]$outputDir = ''
)

# check output dir
if (-not $outputDir) {
    $outputDir = (New-Object -ComObject Shell.Application).NameSpace('shell:Downloads').Self.Path
}
if (-not (Test-Path -LiteralPath $outputDir -PathType Container)) {
    throw "Output directory does not exist or is not a directory: '$outputDir'"
}

# check github cli
if (-not (get-command gh.exe -ErrorAction SilentlyContinue)) {
    throw "Could not find Github CLI gh.exe"
}
$loginStatusStr = (gh auth status --json hosts 2>$Null)
if (-not $loginStatusStr) {
    throw "Github CLI login status unavailable."
}
$loginStatus = ($loginStatusStr | ConvertFrom-Json)
if ($loginStatus.hosts.'github.com'.state -ne 'success') {
    throw "Github CLI is not authenticated to github.com"
}


