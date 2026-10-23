# Task {{id}}: {{title|fix round after review}}

{{include _coder-rules}}

This is a fix round on the branch you own. The reviewer's findings: `{{review}}` (read it all). The previous report: `{{previous}}`.
Do the findings first, in order, each in its own commit or amended into the commit it belongs to only if that commit is still unpushed and the review
says so (otherwise a new commit); a finding you disagree with gets the reason in the report, not a silent skip.
{{extra|}}
{{include _coder-checks}}

Range for the lints is the base the review used: `{{base}}`.

{{include _coder-end}}
