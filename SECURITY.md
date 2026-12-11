# Security policy

([Version française](SECURITY.fr.md))

## Supported versions

Only the latest published version of sillage receives fixes. If you find a problem in an older one, please check that it is still there in the latest version first.

## Reporting a vulnerability

Please do **not** open a public issue or discussion for a security problem.

Use the private reporting of GitHub instead: on the [Security tab of the repository](https://github.com/morfredus/sillage/security), click *Report a vulnerability*. Only the maintainer sees the report. Without a GitHub account, write through the profile [morfredus](https://github.com/morfredus) without putting the details in a public place.

Please include the version, the system, what you did and what happened.

You will get an answer as soon as possible; this is a spare-time project maintained by one person, so allow a few days. Once the problem is fixed and published, the report can be made public with credit to you, unless you prefer to stay anonymous.

## What counts

sillage reads files it does not control: photos, sidecars (XMP, DxO, darktable, Lightcraft), JSON from a host application. A crash, a hang, a memory error or an out-of-bounds read triggered by a crafted file or message is a vulnerability. So is any way to make sillage **write** to a photo or a sidecar when it should not.

## What is not a vulnerability

A wrong statistic or a misread value is a normal [issue](https://github.com/morfredus/sillage/issues). So is an unsupported metadata format.
