/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpResponse.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: brendos- <brendos-@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 15:35:41 by brendos-          #+#    #+#             */
/*   Updated: 2026/12/04 15:35:41 by brendos-         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef HTTPRESPONSE_HPP
#define HTTPRESPONSE_HPP

#include <ctime>
#include <string>
#include <utility>
#include <vector>

class HttpResponse
{
	public:
		HttpResponse();
		HttpResponse(const HttpResponse& other);
		HttpResponse& operator=(const HttpResponse& other);
		~HttpResponse();

		void	setStatus(int code);
		void	setStatus(int code, const std::string& text);
		void	setHeader(const std::string& name, const std::string& value);
		void	setBody(const std::string& body);
		void	setHeadOnly(bool headOnly);
		void	swapBody(std::string& body);

		// O corpo vem de um arquivo, lido pela HttpSession PELO poll (FileJob).
		// keepBodyOnError: se a leitura falhar, fica o corpo atual (pagina de
		// erro padrao); senao a resposta vira um 500.
		void				setBodyFile(const std::string& path, bool keepBodyOnError);
		void				clearBodyFile();
		bool				hasBodyFile() const;
		const std::string&	getBodyFile() const;
		bool				keepsBodyOnError() const;

		int					getStatus() const;
		const std::string&	getStatusText() const;
		bool				hasHeader(const std::string& name) const;
		std::string			getHeader(const std::string& name) const;
		const std::string&	getBody() const;
		bool				isHeadOnly() const;

		std::string			toString() const;

		static std::string		reasonPhrase(int code);
		static HttpResponse		makeError(int code);
		static HttpResponse		makeRedirect(int code, const std::string& location);

		// Datas sem gmtime/localtime/strftime (fora da lista do subject, e que
		// leem /etc/localtime por dentro): so aritmetica a partir do time_t (UTC).
		static std::string		httpDate(time_t t);		// Fri, 04 Dec 2026 18:30:00 GMT
		static std::string		listingDate(time_t t);	// 04-Dec-2026 18:30 (autoindex)

	private:
		static std::string	toLower(const std::string& s);
		static std::string	numToString(size_t n);
		static void			splitTime(time_t t, int fields[7]);

		int												_status;
		std::string										_statusText;
		std::vector<std::pair<std::string, std::string> >	_headers;
		std::string										_body;
		bool											_headOnly;
		std::string										_bodyFile;
		bool											_keepBodyOnError;
};

#endif
