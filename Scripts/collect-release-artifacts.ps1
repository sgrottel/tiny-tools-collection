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

# Collect workflows, runs & artifacts
$repo = "sgrottel/tiny-tools-collection"
$workflowsIgnore = @(
    'GlobalHotKeys Update Native-Nuget-Dependabotwrapper',
    'ToggleDisplay Update Native-Nuget-Dependabotwrapper',
    'release doc update',
    'Dependabot Updates')
$workflows = gh workflow list -R $repo --all --json name,id | ConvertFrom-Json | Where-Object { $_.name -notin $workflowsIgnore }
Write-Host "Found $($workflows.Count) workflows"

$runs = $workflows | ForEach-Object { gh run list -R $Repo -w ($_.id) --status success --branch main --limit 1 --json workflowDatabaseId,workflowName,createdAt,url,databaseId,headSha,number | ConvertFrom-Json }
Write-Host "Found $($runs.Count) runs"

$runArtifacts = $runs | Select-Object -First 200 | ForEach-Object { gh api "repos/$Repo/actions/runs/$($_.databaseId)/artifacts" | ConvertFrom-Json | Select-Object -ExpandProperty artifacts }
Write-Host "Found $($runArtifacts.Count) artifacts from build runs"

$workflowRunsWithArtifacts = $runArtifacts | Select-Object -ExpandProperty workflow_run | Select-Object -ExpandProperty id
$workflowsWithArtifacts = $runs | Where-Object databaseId -in $workflowRunsWithArtifacts | Select-Object -ExpandProperty workflowDatabaseId -Unique

$release = gh release view -R $Repo --json tagName,name,publishedAt,url,assets | ConvertFrom-Json

$newAssets = $runArtifacts | Select-Object @{ Name = "name"; Expression = { $_.name + ".zip" } },@{ Name = "url"; Expression = { $_.archive_download_url } },@{Name="date";Expression={[datetime]$_.created_at}},@{Name="src";Expression={"build"}}
$prevRelAssets = $release.assets | Select-Object -Property name,url,@{Name="date";Expression={[datetime]$release.publishedAt}},@{Name="src";Expression={"previous release"}}
$assets = $newAssets + $prevRelAssets | Select-Object -Property @{ Name="name"; Expression={ if ($_.Name -Match "^(.*)-[0-9\.]*\.zip$") { $matches[1] } else { $_.Name } } },url,@{ Name="version"; Expression={ if ($_.Name -Match "^.*-([0-9\.]*)\.zip$") { [version]($matches[1]) } else { [version]("0.0") } } },@{ Name="filename"; Expression={$_.Name}},date,src

$selectedAssets = $assets | Group-Object -Property name | ForEach-Object { $_.Group | Sort-Object -Property version -Descending | Select-Object -First 1 }

Write-Host "Selected Assets:"
$selectedAssets | Format-Table -Property name,version,src

$ghToken = (gh auth token 2>$null)
$headers = @{}
$headers['Authorization'] = "Bearer $($ghToken.Trim())"

$selectedAssets | ForEach-Object {
    Write-Host "Download: $($_.filename)";
    Invoke-WebRequest -Uri $_.url -OutFile (Join-Path $outputDir $_.filename) -Headers $headers
}

Write-Host "done."
