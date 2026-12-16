# Commercial license: terms and fees

([Version française](COMMERCIAL-LICENSE.fr.md))

> **Draft.** The amounts are indicative, set to match what is usual for a dual-licensed library
> (one-time buyout per product, or a royalty with a sliding rate). They have not been reviewed
> by a lawyer and can be negotiated. Nothing here is binding until a written agreement is signed.
> The scope (engine only, not the `app/` window) is described in [LICENSING.md](LICENSING.md).

The fee follows the **distribution of the product that includes the engine**: the more the product
sells, the more the license is worth, and the lower the effective rate becomes. Pick one of the two
formulas for each product.

## What counts as the "paid product"

The software, service or device that includes the Sillage engine and that the end user pays for
(purchase, subscription, paid tier, or a price bundled with hardware). **Net revenue** is what the
licensee actually receives from it, after taxes and refunds, in a calendar year. If the engine is
only one feature of a larger product, the revenue of that product counts, unless the parties agree
on a share in writing.

## Formula A: one-time license (per product, per major version)

Paid once, for the major version of the paid product the license is meant for. Later minor
versions and fixes of that major version are included. Tier = expected net revenue of the product
over its first 12 months of sale.

| Tier | Net revenue of the product, first 12 months | One-time fee |
|---|---|---|
| 1 | up to 25 000 € | 490 € |
| 2 | up to 100 000 € | 1 900 € |
| 3 | up to 500 000 € | 5 900 € |
| 4 | up to 2 000 000 € | 14 900 € |
| 5 | above 2 000 000 € | by agreement (starting at 30 000 €) |

If the product ends up in a higher tier, the difference is due when it passes the limit. A new
major version of the paid product needs a new license, at 50 % of the fee of its tier.

## Formula B: royalty on sales

A percentage of the net revenue of the paid product, **sliding by slice** (each rate applies only to
the part of the yearly revenue inside its slice):

| Yearly net revenue slice | Rate |
|---|---|
| first 20 000 € | 0 % |
| 20 000 € to 100 000 € | 5 % |
| 100 000 € to 500 000 € | 3 % |
| 500 000 € to 2 000 000 € | 2 % |
| 2 000 000 € to 10 000 000 € | 1 % |
| above 10 000 000 € | 0.5 % |

Paid every quarter, with a short statement of the revenue (no customer data). Minimum of 250 € a
year once the first slice is passed. Example: 150 000 € of yearly revenue gives
80 000 × 5 % + 50 000 × 3 % = 5 500 €, about 3.7 % overall.

## Common conditions

- One license per product. Several products or several editions of the same one are separate licenses.
- The licensee may not sell or sublicense the engine on its own, or as a competing library.
- The licensee keeps the Sillage copyright notice and a mention "Includes Sillage" in the about box
  or the documentation. This mention can be waived in writing.
- The licensee keeps its own code closed. Changes made to the engine itself are not required to be
  published, but a contribution back is welcome.
- Records of sales are kept for 3 years. A check can be requested once a year, at the licensor's cost,
  through an independent third party, with a notice of 30 days.
- The license ends if the fee is not paid within 60 days of a written reminder. Copies sold before
  that date stay covered.
- Support (updates of the engine, answers by e-mail) is included for 12 months with formula A and
  for as long as the royalty is paid with formula B.
- The cases that stay free are those of the table in [LICENSING.md](LICENSING.md).

## Ask for a license

Write through the GitHub profile [morfredus](https://github.com/morfredus) with the name of the
product, its price and its expected distribution.
