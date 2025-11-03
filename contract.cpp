#include <eosio/eosio.hpp>
#include <eosio/asset.hpp>
using namespace eosio;

CONTRACT eosconverter : public contract {
    public:
        using contract::contract;

        TABLE Configs {
            name     recipient;

            uint64_t primary_key() const {
                return recipient.value;
            }
        };

        using config_table = eosio::multi_index<"configs"_n, Configs>;

        ACTION configure( name recipient ){
            require_auth(get_self());

            check(is_account(recipient), "Recipient account does not exist");

            config_table configs(get_self(), get_self().value);
            auto itr = configs.find(recipient.value);
            if( itr == configs.end() ) {
                configs.emplace(get_self(), [&]( auto& row ) {
                    row.recipient = recipient;
                });
            } else {
                configs.modify(itr, get_self(), [&]( auto& row ) {
                    row.recipient = recipient;
                });
            }
        }

        [[eosio::on_notify("core.vaulta::transfer")]]
        void on_transfer( name from, name to, asset quantity, std::string memo ) {
            if (to != get_self() || from == get_self()) {
                return;
            }

            check(quantity.symbol == symbol("A", 4), "Only $A token transfers are accepted");
            check(quantity.amount > 0, "Transfer amount must be positive");

            config_table configs(get_self(), get_self().value);
            auto itr = configs.begin();
            check(itr != configs.end(), "Recipient not configured");
            name recipient = itr->recipient;
            asset converted_amount = asset(quantity.amount, symbol("EOS", 4));
            action(
                permission_level{get_self(), "active"_n},
                "core.vaulta"_n,
                "swapto"_n,
                std::make_tuple(get_self(), recipient, quantity, std::string(""))
            ).send();
        }

};
