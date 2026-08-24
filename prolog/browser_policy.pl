:- module(browser_policy, [validate_default_config/0, supported_scheme/1, valid_resource_limit/1]).

supported_scheme(file).
supported_scheme(http).
supported_scheme(https).

valid_resource_limit(max_response_bytes, Bytes) :- integer(Bytes), Bytes > 0, Bytes =< 67108864.
valid_resource_limit(max_redirects, Redirects) :- integer(Redirects), Redirects >= 0, Redirects =< 100.
valid_resource_limit(max_dom_depth, Depth) :- integer(Depth), Depth > 0, Depth =< 4096.
valid_resource_limit(request_timeout_ms, Timeout) :- integer(Timeout), Timeout > 0, Timeout =< 120000.
valid_resource_limit(max_cookie_bytes, Bytes) :- integer(Bytes), Bytes > 0, Bytes =< 4096.
valid_resource_limit(max_total_cookie_bytes, Bytes) :- integer(Bytes), Bytes > 0, Bytes =< 1048576.
valid_resource_limit(max_storage_bytes, Bytes) :- integer(Bytes), Bytes > 0, Bytes =< 52428800.

default_setting(user_agent, 'browser-engine/0.1').
default_setting(max_response_bytes, 4194304).
default_setting(max_redirects, 5).
default_setting(max_dom_depth, 256).
default_setting(request_timeout_ms, 5000).
default_setting(max_cookie_bytes, 4096).
default_setting(max_total_cookie_bytes, 65536).
default_setting(max_storage_bytes, 5242880).

validate_default_config :-
    default_setting(max_response_bytes, Bytes),
    valid_resource_limit(max_response_bytes, Bytes),
    default_setting(max_redirects, Redirects),
    valid_resource_limit(max_redirects, Redirects),
    default_setting(max_dom_depth, Depth),
    valid_resource_limit(max_dom_depth, Depth),
    default_setting(request_timeout_ms, Timeout),
    valid_resource_limit(request_timeout_ms, Timeout),
    default_setting(max_cookie_bytes, CookieBytes),
    valid_resource_limit(max_cookie_bytes, CookieBytes),
    default_setting(max_total_cookie_bytes, TotalCookieBytes),
    valid_resource_limit(max_total_cookie_bytes, TotalCookieBytes),
    default_setting(max_storage_bytes, StorageBytes),
    valid_resource_limit(max_storage_bytes, StorageBytes),
    default_setting(user_agent, UserAgent),
    atom(UserAgent),
    atom_length(UserAgent, Length),
    Length > 0.
