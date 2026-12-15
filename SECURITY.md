# Reporting a security issue in OptiDrive

Contact the OptiDrive maintainer privately. Check the [fork’s Security page](https://github.com/OptiBunny/OptiDrive/security) for a private reporting option. If you have no private contact and that option is unavailable, ask the maintainer for a confidential channel. Keep details out of public issues, comments and pull requests.

## What to send privately

- The affected commit, operating system and build options.
- What happened and how it could affect a player.
- The shortest steps that reproduce the problem using synthetic data.

Leave out game files, disk images, screenshots, saved scores, personal paths and unedited logs. If another project is affected, coordinate disclosure privately with its maintainers.

## Reviewing a fix

Check file parsing, save locations and launcher arguments against the [security model](SECURITY_MODEL.md). Verify the correction with a small synthetic example and a normal input. Keep sensitive evidence private.
