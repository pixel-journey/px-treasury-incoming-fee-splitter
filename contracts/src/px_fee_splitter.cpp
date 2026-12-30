#include <eosio/action.hpp>
#include <eosio/asset.hpp>
#include <eosio/eosio.hpp>
#include <eosio/singleton.hpp>
#include <string>
#include <tuple>
#include <vector>

using namespace eosio;

/**
 * Educational incoming fee splitter contract for WAX / Antelope.
 *
 * Teaches:
 * - Exact-sum basis-point configuration: sum(legs.bps) == 10000 (100.00%), unique recipients, <= 8 legs
 * - __uint128_t floor allocation for legs 0..n-2 with exact remainder assigned to the last leg
 *   so sum(allocations) == incoming quantity.amount with zero stuck dust
 * - Strict get_first_receiver() check in [[eosio::on_notify("*::transfer")]]
 * - Inline eosio.token::transfer fan-out
 *
 * Educational example — not deployed on mainnet and not audited.
 */
CONTRACT px_fee_splitter : public contract {
public:
    using contract::contract;

    static constexpr uint32_t MAX_BPS = 10000;
    static constexpr size_t MAX_LEGS = 8;

    struct split_leg {
        name recipient;
        uint32_t bps = 0;
    };

    struct [[eosio::table]] split_config {
        name token_contract;
        symbol token_symbol;
        std::vector<split_leg> legs;
        bool paused = false;
    };

    using config_singleton = singleton<"config"_n, split_config>;

    [[eosio::action]]
    void configure(
        const name& token_contract,
        const symbol& token_symbol,
        const std::vector<split_leg>& legs,
        bool paused
    ) {
        require_auth(get_self());
        check(is_account(token_contract), "token contract does not exist");
        check(token_symbol.is_valid(), "invalid token symbol");
        check(!legs.empty() && legs.size() <= MAX_LEGS, "legs count must be 1..8");

        uint32_t total_bps = 0;
        for (size_t i = 0; i < legs.size(); ++i) {
            check(is_account(legs[i].recipient), "recipient account does not exist");
            check(legs[i].recipient != get_self(), "recipient cannot be splitter itself");
            check(legs[i].bps > 0 && legs[i].bps <= MAX_BPS, "leg bps must be 1..10000");
            for (size_t j = 0; j < i; ++j) {
                check(legs[j].recipient != legs[i].recipient, "duplicate recipient in legs");
            }
            total_bps += legs[i].bps;
        }
        check(total_bps == MAX_BPS, "leg bps must sum to exactly 10000");

        config_singleton cs(get_self(), get_self().value);
        split_config cfg{};
        cfg.token_contract = token_contract;
        cfg.token_symbol = token_symbol;
        cfg.legs = legs;
        cfg.paused = paused;
        cs.set(cfg, get_self());
    }

    [[eosio::on_notify("*::transfer")]]
    void on_transfer(const name& from, const name& to, const asset& quantity, const std::string& memo) {
        if (from == get_self() || to != get_self()) return;

        config_singleton cs(get_self(), get_self().value);
        check(cs.exists(), "splitter not configured");
        const auto cfg = cs.get();

        check(get_first_receiver() == cfg.token_contract, "unexpected token contract");
        check(!cfg.paused, "splitter is paused");
        check(quantity.symbol == cfg.token_symbol, "symbol mismatch");
        check(quantity.amount > 0, "transfer amount must be positive");

        const uint64_t total = static_cast<uint64_t>(quantity.amount);
        uint64_t distributed = 0;

        for (size_t i = 0; i < cfg.legs.size(); ++i) {
            uint64_t share = 0;
            if (i + 1 == cfg.legs.size()) {
                // Assign exact remainder to the final leg so sum(shares) == total (zero dust).
                share = total - distributed;
            } else {
                const __uint128_t num = static_cast<__uint128_t>(total) * cfg.legs[i].bps;
                share = static_cast<uint64_t>(num / MAX_BPS);
                distributed += share;
            }

            if (share > 0) {
                asset payout{static_cast<int64_t>(share), cfg.token_symbol};
                action(
                    permission_level{get_self(), "active"_n},
                    cfg.token_contract,
                    "transfer"_n,
                    std::make_tuple(get_self(), cfg.legs[i].recipient, payout, std::string("fee split"))
                ).send();
            }
        }
    }
};
